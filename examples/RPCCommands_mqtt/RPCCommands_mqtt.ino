// =============================================================
// RPCCommands_mqtt — Autoconnecto SDK example
//
// Pair sketch: examples/RPCCommands_http/RPCCommands_http.ino
//   (HTTPS cannot receive dashboard RPC; see that sketch header.)
//
// PURPOSE
//   Demonstrates how to receive and reply to RPC commands sent
//   from the Autoconnecto dashboard RPC Widget. Keep sdk.loop()
//   running so MQTT recovers after a Wi‑Fi/router flap.
//
// NOTE
//   Raspberry Pi mirrors of these examples live under `raspberrypi/`.
//
//   RPC = fire-and-forget command with a response. Unlike
//   shared attributes (persistent state), RPC commands are
//   one-time triggers: reboot, open door, get diagnostics, etc.
//
// DASHBOARD WIDGETS THAT WORK WITH THIS SKETCH
//   - RPC Widget configured with any of the methods below
//
// RPC METHODS HANDLED
//   ping            — returns pong + uptime
//   getStatus       — returns heap, RSSI, uptime, channel states
//   getDiagnostics  — returns ESP32 chip info + WiFi signal
//   reboot          — restarts the device after replying
//   reset           — turns off all relays, resets volumes/voltages
//   relay_set       — drives a specific channel ON or OFF
//                     params: { channel: 1, state: 1 }
//   setValue        — writes an arbitrary client attribute
//                     params: { key: "myKey", value: 42 }
//   telemetry_burst — sends N telemetry readings rapidly (test tool)
//                     params: { count: 5 }
//
// RULE: always call sdk.replyRPC() — even for unknown methods.
//   Never drop an RPC silently; dashboard will time out waiting.
//
// KEYS USED (same across all examples — one dashboard for all)
//   Shared attrs (in) : channel1–channel4, volume,
//                       limitVoltage1/2/3
//   Client attrs (out): channel1–channel4, volume,
//                       setVoltage1/2/3,
//                       freeHeap, wifiRSSI, uptime, sdkVersion
//   Telemetry         : temperature, humidity, current, power,
//                       voltage1, voltage2, voltage3
// =============================================================

#include <AutoconnectoSDK.h>
// ---- Enter your Wi-Fi / device credentials below ----
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define DEVICE_TOKEN "YOUR_DEVICE_TOKEN"

AutoconnectoSDK sdk;

// TLS: AUTOCONNECTO_ROOT_CA from AutoconnectoIsrgRoots.h (via AutoconnectoSDK.h)

// ============================================================
// HARDWARE PINS — adjust to your wiring
// ============================================================

#define RELAY_PIN_1   2
#define RELAY_PIN_2   4
#define RELAY_PIN_3   5
#define RELAY_PIN_4   18

// ============================================================
// DEVICE STATE — mirrors SwitchControl keys exactly
// ============================================================

bool  channelState[5] = {false, false, false, false, false};
int   burstRemaining  = 0;
float volume          = 0.0f;
float setVoltage1     = 245.0f;
float setVoltage2     = 245.0f;
float setVoltage3     = 245.0f;

// ============================================================
// HELPER
// ============================================================

void applyChannel(int ch, float raw) {
  if (ch < 1 || ch > 4) return;
  bool state = (raw > 0.5f);
  channelState[ch] = state;
  int pin = -1;
  switch (ch) {
    case 1: pin = RELAY_PIN_1; break;
    case 2: pin = RELAY_PIN_2; break;
    case 3: pin = RELAY_PIN_3; break;
    case 4: pin = RELAY_PIN_4; break;
  }
  if (pin >= 0) digitalWrite(pin, state ? HIGH : LOW);
  sdk.sendClientAttribute("channel" + String(ch), state ? 1.0f : 0.0f);
}

// ============================================================
// ATTRIBUTE CALLBACK — Switch / Slider (shared attrs)
// ============================================================

void onAttributeUpdate(const String& key, float value) {
  Serial.printf("[ATTR] %s = %.2f\n", key.c_str(), value);
  if (key == "channel1") { applyChannel(1, value); return; }
  if (key == "channel2") { applyChannel(2, value); return; }
  if (key == "channel3") { applyChannel(3, value); return; }
  if (key == "channel4") { applyChannel(4, value); return; }
  if (key == "volume") {
    volume = value;
    sdk.sendClientAttribute("volume", volume);
    return;
  }
  if (key == "limitVoltage1") {
    setVoltage1 = value;
    sdk.sendClientAttribute("setVoltage1", setVoltage1);
    return;
  }
  if (key == "limitVoltage2") {
    setVoltage2 = value;
    sdk.sendClientAttribute("setVoltage2", setVoltage2);
    return;
  }
  if (key == "limitVoltage3") {
    setVoltage3 = value;
    sdk.sendClientAttribute("setVoltage3", setVoltage3);
    return;
  }
}

// ============================================================
// RPC CALLBACK
// ============================================================

void onRPC(const String& method, JsonObject payload) {
  Serial.printf("[RPC] method=%s\n", method.c_str());

  JsonObject params = payload["params"].as<JsonObject>();

  // ----------------------------------------------------------
  // PING
  // ----------------------------------------------------------
  if (method == "ping") {
    StaticJsonDocument<128> reply;
    reply["success"] = true;
    reply["message"] = "pong";
    reply["uptime"]  = millis();
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // GET STATUS
  // ----------------------------------------------------------
  if (method == "getStatus") {
    StaticJsonDocument<256> reply;
    reply["success"]    = true;
    reply["uptime"]     = millis();
    reply["freeHeap"]   = ESP.getFreeHeap();
    reply["wifiRSSI"]   = WiFi.RSSI();
    reply["channel1"]   = channelState[1] ? 1 : 0;
    reply["channel2"]   = channelState[2] ? 1 : 0;
    reply["channel3"]   = channelState[3] ? 1 : 0;
    reply["channel4"]   = channelState[4] ? 1 : 0;
    reply["volume"]     = volume;
    reply["setVoltage1"] = setVoltage1;
    reply["setVoltage2"] = setVoltage2;
    reply["setVoltage3"] = setVoltage3;
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // GET DIAGNOSTICS
  // ----------------------------------------------------------
  if (method == "getDiagnostics") {
    StaticJsonDocument<256> reply;
    reply["success"]   = true;
    reply["uptime"]    = millis();
    reply["freeHeap"]  = ESP.getFreeHeap();
    reply["flashSize"] = ESP.getFlashChipSize();
    reply["chipRev"]   = ESP.getChipRevision();
    reply["wifiRSSI"]  = WiFi.RSSI();
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // RELAY SET — drive a specific channel
  // params: { channel: 1, state: 1 }
  // ----------------------------------------------------------
  if (method == "set_channel_state" || method == "relay_set") {
    int  ch    = params["channel"] | 1;
    bool state = (int)(params["state"] | 0) > 0;

    if (ch < 1 || ch > 4) {
      StaticJsonDocument<64> err;
      err["success"] = false;
      err["message"] = "channel must be 1-4";
      sdk.replyRPC(err);
      return;
    }

    applyChannel(ch, state ? 1.0f : 0.0f);

    StaticJsonDocument<128> reply;
    reply["success"] = true;
    reply["channel"] = ch;
    reply["state"]   = state ? 1 : 0;
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // SET VALUE — write an arbitrary client attribute
  // params: { key: "myKey", value: 42 }
  // ----------------------------------------------------------
  if (method == "setValue") {
    const char* key = params["key"] | "";
    float       val = params["value"] | 0.0f;

    if (strlen(key) == 0) {
      StaticJsonDocument<64> err;
      err["success"] = false;
      err["message"] = "key is required";
      sdk.replyRPC(err);
      return;
    }

    sdk.sendClientAttribute(String(key), val);

    StaticJsonDocument<128> reply;
    reply["success"] = true;
    reply["key"]     = key;
    reply["value"]   = val;
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // RESET — turn off all channels, restore voltage defaults
  // ----------------------------------------------------------
  if (method == "reset") {
    for (int i = 1; i <= 4; i++) applyChannel(i, 0.0f);
    volume = 0.0f;
    sdk.sendClientAttribute("volume", 0.0f);
    setVoltage1 = 245.0f; setVoltage2 = 245.0f; setVoltage3 = 245.0f;
    sdk.sendClientAttribute("setVoltage1", setVoltage1);
    sdk.sendClientAttribute("setVoltage2", setVoltage2);
    sdk.sendClientAttribute("setVoltage3", setVoltage3);

    StaticJsonDocument<64> reply;
    reply["success"] = true;
    reply["message"] = "Reset complete";
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // TELEMETRY BURST — send N rapid readings (test tool)
  // params: { count: 5 }
  // ----------------------------------------------------------
  if (method == "telemetry_burst") {
    int count = params["count"] | 5;
    if (count < 1)  count = 1;
    if (count > 20) count = 20;
    burstRemaining = count;

    StaticJsonDocument<128> reply;
    reply["success"] = true;
    reply["armed"]   = count;
    reply["message"] =
      "Burst armed; samples send on the normal 35s interval (no RPC stall)";
    sdk.replyRPC(reply);
    return;
  }

  // ----------------------------------------------------------
  // REBOOT — always reply before restarting
  // ----------------------------------------------------------
  if (method == "reboot") {
    StaticJsonDocument<64> reply;
    reply["success"] = true;
    reply["message"] = "Reboot accepted";
    sdk.replyRPC(reply);
    delay(1000);
    ESP.restart();
    return;
  }

  // ----------------------------------------------------------
  // UNKNOWN METHOD — never drop silently
  // ----------------------------------------------------------
  StaticJsonDocument<128> unknown;
  unknown["success"] = false;
  unknown["message"] = "Unknown method";
  unknown["method"]  = method;
  sdk.replyRPC(unknown);
}

// ============================================================
// CONNECTION CALLBACK
// ============================================================

void onConnect(bool connected) {
  Serial.println("[NET] Connected");
  sdk.requestSharedAttributes();
}

void onDisconnect(bool connected) {
  Serial.println("[NET] Disconnected");
}

// ============================================================
// SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(RELAY_PIN_1, OUTPUT); digitalWrite(RELAY_PIN_1, LOW);
  pinMode(RELAY_PIN_2, OUTPUT); digitalWrite(RELAY_PIN_2, LOW);
  pinMode(RELAY_PIN_3, OUTPUT); digitalWrite(RELAY_PIN_3, LOW);
  pinMode(RELAY_PIN_4, OUTPUT); digitalWrite(RELAY_PIN_4, LOW);

  SDKConfig config;
  config.wifiSSID = WIFI_SSID;
  config.wifiPassword = WIFI_PASSWORD;
  config.mqttHost         = "mqtt.autoconnecto.in";
  config.mqttPort         = 8883;
  config.wssPort          = 8084;
  config.deviceToken = DEVICE_TOKEN;
  config.enableWS         = true;
  config.enableMQTT       = true;
  config.allowInsecureTLS = false;
  config.rootCA           = AUTOCONNECTO_ROOT_CA;
  config.enableSerialLogs = true;

  sdk.onAttributeUpdate(onAttributeUpdate);
  sdk.onRPC(onRPC);
  sdk.onConnect(onConnect);
  sdk.onDisconnect(onDisconnect);

  sdk.begin(config);
  sdk.requestSharedAttributes();

  Serial.println("[SDK] RPCCommands_mqtt started");
}

// ============================================================
// LOOP
// ============================================================

unsigned long lastTelemetry  = 0;
unsigned long lastAttrReport = 0;

void loop() {
  sdk.loop();

  unsigned long now = millis();

  if (now - lastTelemetry > 35000) {
    lastTelemetry = now;
    StaticJsonDocument<256> reading;
    reading["temperature"] = (float)random(20, 35);
    reading["humidity"] = (float)random(40, 80);
    reading["current"] = (float)random(1, 10);
    reading["power"] = (float)random(100, 500);
    reading["voltage1"] = (float)random(220, 280);
    reading["voltage2"] = (float)random(220, 280);
    reading["voltage3"] = (float)random(220, 280);
    if (burstRemaining > 0) {
      reading["burstValue"] = (float)random(1, 100);
      burstRemaining--;
    }
    sdk.sendTelemetry(reading);
  }

  if (now - lastAttrReport > 30000) {
    lastAttrReport = now;
    StaticJsonDocument<128> attrs;
    attrs["freeHeap"]   = ESP.getFreeHeap();
    attrs["wifiRSSI"]   = WiFi.RSSI();
    attrs["uptime"]     = millis() / 1000;
    attrs["sdkVersion"] = 1.0;
    sdk.sendClientAttributes(attrs);
  }

  delay(10);
}
