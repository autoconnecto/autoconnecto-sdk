// =============================================================
// BasicTelemetry_coaps — Autoconnecto ESP32 example
//
// PURPOSE
//   Send telemetry over CoAPS (DTLS PSK) without MQTT/TCP.
//   Default target: UDP 5686 = DTLS 1.2 TLS_PSK_WITH_AES_128_CCM_8
//   (companion sidecar). Prefer 5684 (DTLS 1.3) when the stack can.
//
// SETUP
//   1. Create a device in the app.
//   2. Check connectivity → CoAP → Reveal PSK (identity + hex key).
//   4. Flash this sketch (esp32:esp32:esp32).
//
// PATH
//   POST coaps://host:port/devices/me/telemetry  (JSON, Content-Format 50)
//   Success = CoAP 2.04. Free plan stores at most one reading / 30 s.
//
// KEYS (same as BasicTelemetry_mqtt so one dashboard works for both)
//   temperature, humidity, current, power, voltage1, voltage2, voltage3
// =============================================================

#include <WiFi.h>
#include <WiFiUdp.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/timing.h>
#include <mbedtls/error.h>
#include <mbedtls/ssl_ciphersuites.h>
#include <mbedtls/net_sockets.h>

// ---- Enter your Wi-Fi / device credentials below ----
//
// CoAPS uses a DTLS PSK from Check connectivity → Reveal PSK
// (not the device access token). Prefer UDP 5686 (DTLS 1.2 CCM_8)
// on ESP32 Arduino; UDP 5684 is DTLS 1.3 (lemon-tls).
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
// Optional: used only if you POST to /devices/<token>/telemetry.
// Prefer /devices/me/telemetry with the PSK identity.
#define DEVICE_TOKEN "YOUR_DEVICE_TOKEN"
#define COAPS_HOST "api.autoconnecto.in"
// 5686 = DTLS 1.2 CCM_8 companion (ESP32-friendly)
// 5684 = DTLS 1.3 external PSK (preferred when the stack supports it)
#define COAPS_PORT 5686
#define COAPS_PSK_IDENTITY "YOUR_DEVICE_ID"
// 32 hex chars = 16 bytes
#define COAPS_PSK_HEX "0123456789abcdef0123456789abcdef"

#ifndef COAPS_HOST
#define COAPS_HOST "api.autoconnecto.in"
#endif
#ifndef COAPS_PORT
#define COAPS_PORT 5686
#endif

static const uint32_t TELEMETRY_INTERVAL_MS = 35000;

static WiFiUDP gUdp;
static mbedtls_ssl_context gSsl;
static mbedtls_ssl_config gConf;
static mbedtls_entropy_context gEntropy;
static mbedtls_ctr_drbg_context gCtrDrbg;
static mbedtls_timing_delay_context gTimer;
static bool gSslReady = false;
static uint16_t gMsgId = 1;
static uint8_t gPskBytes[32];
static size_t gPskLen = 0;

static int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  return -1;
}

static bool parsePskHex(const char* hex, uint8_t* out, size_t* outLen, size_t maxLen) {
  size_t n = strlen(hex);
  if (n == 0 || (n % 2) != 0 || (n / 2) > maxLen) return false;
  for (size_t i = 0; i < n; i += 2) {
    int hi = hexNibble(hex[i]);
    int lo = hexNibble(hex[i + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i / 2] = (uint8_t)((hi << 4) | lo);
  }
  *outLen = n / 2;
  return true;
}

static void printMbedErr(const char* where, int ret) {
  char buf[96];
  mbedtls_strerror(ret, buf, sizeof(buf));
  Serial.printf("[COAPS] %s: %d (%s)\n", where, ret, buf);
}

static int udpSend(void* /*ctx*/, const unsigned char* buf, size_t len) {
  IPAddress ip;
  if (!WiFi.hostByName(COAPS_HOST, ip)) {
    return MBEDTLS_ERR_NET_SEND_FAILED;
  }
  if (!gUdp.beginPacket(ip, COAPS_PORT)) {
    return MBEDTLS_ERR_NET_SEND_FAILED;
  }
  size_t wrote = gUdp.write(buf, len);
  if (!gUdp.endPacket() || wrote != len) {
    return MBEDTLS_ERR_NET_SEND_FAILED;
  }
  return (int)wrote;
}

static int udpRecv(void* /*ctx*/, unsigned char* buf, size_t len) {
  int packetSize = gUdp.parsePacket();
  if (packetSize <= 0) {
    return MBEDTLS_ERR_SSL_WANT_READ;
  }
  int n = gUdp.read(buf, len);
  if (n <= 0) {
    return MBEDTLS_ERR_SSL_WANT_READ;
  }
  return n;
}

static int udpRecvTimeout(void* ctx, unsigned char* buf, size_t len, uint32_t timeoutMs) {
  uint32_t start = millis();
  do {
    int ret = udpRecv(ctx, buf, len);
    if (ret != MBEDTLS_ERR_SSL_WANT_READ) {
      return ret;
    }
    delay(5);
  } while ((millis() - start) < timeoutMs);
  return MBEDTLS_ERR_SSL_TIMEOUT;
}

// Minimal CoAP confirmable POST builder (Uri-Path segments + Content-Format 50).
static size_t buildCoapPost(uint8_t* out, size_t outMax, uint16_t messageId,
                            const char* const* pathSegs, size_t pathCount,
                            const uint8_t* payload, size_t payloadLen) {
  if (outMax < 8) return 0;
  const uint8_t tokenLen = 2;
  size_t off = 0;
  out[off++] = (uint8_t)((1 << 6) | (0 /* CON */ << 4) | tokenLen);
  out[off++] = 0x02;  // POST
  out[off++] = (uint8_t)(messageId >> 8);
  out[off++] = (uint8_t)(messageId & 0xff);
  out[off++] = 0xA1;  // token
  out[off++] = 0x5C;

  int lastOpt = 0;
  auto writeOpt = [&](int optNum, const uint8_t* val, size_t valLen) -> bool {
    int delta = optNum - lastOpt;
    lastOpt = optNum;
    uint8_t deltaNibble;
    uint8_t lenNibble;
    size_t need = 1 + valLen;
    if (delta < 13) deltaNibble = (uint8_t)delta;
    else if (delta < 269) {
      deltaNibble = 13;
      need += 1;
    } else return false;
    if (valLen < 13) lenNibble = (uint8_t)valLen;
    else if (valLen < 269) {
      lenNibble = 13;
      need += 1;
    } else return false;
    if (off + need > outMax) return false;
    out[off++] = (uint8_t)((deltaNibble << 4) | lenNibble);
    if (deltaNibble == 13) out[off++] = (uint8_t)(delta - 13);
    if (lenNibble == 13) out[off++] = (uint8_t)(valLen - 13);
    memcpy(out + off, val, valLen);
    off += valLen;
    return true;
  };

  for (size_t i = 0; i < pathCount; i++) {
    const char* seg = pathSegs[i];
    if (!writeOpt(11, (const uint8_t*)seg, strlen(seg))) return 0;
  }
  const uint8_t cf = 50;  // application/json
  if (!writeOpt(12, &cf, 1)) return 0;

  if (payload && payloadLen) {
    if (off + 1 + payloadLen > outMax) return 0;
    out[off++] = 0xFF;
    memcpy(out + off, payload, payloadLen);
    off += payloadLen;
  }
  return off;
}

static bool parseCoapCode(const uint8_t* buf, size_t len, char* codeOut, size_t codeOutLen) {
  if (len < 4 || codeOutLen < 5) return false;
  uint8_t code = buf[1];
  snprintf(codeOut, codeOutLen, "%u.%02u", (unsigned)(code >> 5), (unsigned)(code & 0x1f));
  return true;
}

static void wifiConnect() {
  Serial.printf("[WIFI] connecting SSID len=%u\n", (unsigned)strlen(WIFI_SSID));
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < 45000) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] ok ip=%s rssi=%d\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("[WIFI] FAILED");
  }
}

static void sslFree() {
  if (gSslReady) {
    mbedtls_ssl_free(&gSsl);
    mbedtls_ssl_config_free(&gConf);
    mbedtls_ctr_drbg_free(&gCtrDrbg);
    mbedtls_entropy_free(&gEntropy);
    gSslReady = false;
  }
}

static bool sslHandshake() {
  sslFree();
  if (!parsePskHex(COAPS_PSK_HEX, gPskBytes, &gPskLen, sizeof(gPskBytes))) {
    Serial.println("[COAPS] bad COAPS_PSK_HEX");
    return false;
  }

  mbedtls_ssl_init(&gSsl);
  mbedtls_ssl_config_init(&gConf);
  mbedtls_entropy_init(&gEntropy);
  mbedtls_ctr_drbg_init(&gCtrDrbg);

  const char* pers = "ac-coaps";
  int ret = mbedtls_ctr_drbg_seed(&gCtrDrbg, mbedtls_entropy_func, &gEntropy,
                                  (const unsigned char*)pers, strlen(pers));
  if (ret != 0) {
    printMbedErr("ctr_drbg_seed", ret);
    return false;
  }

  ret = mbedtls_ssl_config_defaults(&gConf, MBEDTLS_SSL_IS_CLIENT,
                                    MBEDTLS_SSL_TRANSPORT_DATAGRAM,
                                    MBEDTLS_SSL_PRESET_DEFAULT);
  if (ret != 0) {
    printMbedErr("config_defaults", ret);
    return false;
  }

  mbedtls_ssl_conf_authmode(&gConf, MBEDTLS_SSL_VERIFY_NONE);
  mbedtls_ssl_conf_rng(&gConf, mbedtls_ctr_drbg_random, &gCtrDrbg);
  mbedtls_ssl_conf_handshake_timeout(&gConf, 1000, 16000);

  // Force the companion cipher on 5686.
  static const int pskSuites[] = {
      MBEDTLS_TLS_PSK_WITH_AES_128_CCM_8,
      0,
  };
  mbedtls_ssl_conf_ciphersuites(&gConf, pskSuites);

  ret = mbedtls_ssl_conf_psk(&gConf, gPskBytes, gPskLen,
                             (const unsigned char*)COAPS_PSK_IDENTITY,
                             strlen(COAPS_PSK_IDENTITY));
  if (ret != 0) {
    printMbedErr("conf_psk", ret);
    return false;
  }

  ret = mbedtls_ssl_setup(&gSsl, &gConf);
  if (ret != 0) {
    printMbedErr("ssl_setup", ret);
    return false;
  }

  mbedtls_ssl_set_timer_cb(&gSsl, &gTimer, mbedtls_timing_set_delay, mbedtls_timing_get_delay);
  mbedtls_ssl_set_bio(&gSsl, nullptr, udpSend, udpRecv, udpRecvTimeout);
  mbedtls_ssl_set_hostname(&gSsl, COAPS_HOST);

  if (!gUdp.begin(0)) {
    Serial.println("[COAPS] UDP begin failed");
    return false;
  }

  Serial.printf("[COAPS] handshake %s:%u identity_len=%u psk_len=%u\n",
                COAPS_HOST, (unsigned)COAPS_PORT,
                (unsigned)strlen(COAPS_PSK_IDENTITY), (unsigned)gPskLen);

  uint32_t start = millis();
  while ((ret = mbedtls_ssl_handshake(&gSsl)) != 0) {
    if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
      printMbedErr("handshake", ret);
      return false;
    }
    if ((millis() - start) > 20000) {
      Serial.println("[COAPS] handshake timeout");
      return false;
    }
    delay(10);
  }

  Serial.printf("[COAPS] secure ok cipher=%s\n", mbedtls_ssl_get_ciphersuite(&gSsl));
  gSslReady = true;
  return true;
}

static bool sendTelemetry() {
  if (!gSslReady && !sslHandshake()) {
    return false;
  }

  char body[192];
  float t = 20.0f + (millis() % 1000) / 100.0f;
  snprintf(body, sizeof(body),
           "{\"temperature\":%.2f,\"humidity\":45.0,\"current\":1.2,"
           "\"power\":220.0,\"voltage1\":230.0,\"voltage2\":231.0,\"voltage3\":229.0,"
           "\"coaps_port\":%u,\"uptime_s\":%lu}",
           t, (unsigned)COAPS_PORT, (unsigned long)(millis() / 1000UL));

  const char* path[] = {"devices", "me", "telemetry"};
  uint8_t packet[320];
  size_t packetLen = buildCoapPost(packet, sizeof(packet), gMsgId++, path, 3,
                                   (const uint8_t*)body, strlen(body));
  if (packetLen == 0) {
    Serial.println("[COAPS] coap build failed");
    return false;
  }

  int ret = mbedtls_ssl_write(&gSsl, packet, packetLen);
  if (ret <= 0) {
    printMbedErr("ssl_write", ret);
    gSslReady = false;
    return false;
  }
  Serial.printf("[COAPS] sent %d bytes body=%s\n", ret, body);

  uint8_t resp[128];
  uint32_t start = millis();
  int got = -1;
  while ((millis() - start) < 8000) {
    got = mbedtls_ssl_read(&gSsl, resp, sizeof(resp));
    if (got > 0) break;
    if (got != MBEDTLS_ERR_SSL_WANT_READ && got != MBEDTLS_ERR_SSL_WANT_WRITE &&
        got != MBEDTLS_ERR_SSL_TIMEOUT) {
      printMbedErr("ssl_read", got);
      gSslReady = false;
      return false;
    }
    delay(10);
  }
  if (got <= 0) {
    Serial.println("[COAPS] no CoAP reply");
    return false;
  }

  char code[8];
  if (!parseCoapCode(resp, (size_t)got, code, sizeof(code))) {
    Serial.println("[COAPS] bad CoAP reply");
    return false;
  }
  Serial.printf("[COAPS] reply code=%s bytes=%d\n", code, got);
  return strcmp(code, "2.04") == 0 || strcmp(code, "2.01") == 0 || strcmp(code, "2.05") == 0;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("[COAPS] BasicTelemetry_coaps start");
  wifiConnect();
  if (WiFi.status() == WL_CONNECTED) {
    sslHandshake();
  }
}

void loop() {
  static uint32_t last = 0;
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnect();
    gSslReady = false;
  }
  if (WiFi.status() == WL_CONNECTED && (last == 0 || (millis() - last) >= TELEMETRY_INTERVAL_MS)) {
    last = millis();
    bool ok = sendTelemetry();
    Serial.printf("[COAPS] telemetry ok=%d\n", ok ? 1 : 0);
  }
  delay(50);
}
