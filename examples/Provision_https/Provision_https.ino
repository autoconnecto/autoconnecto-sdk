// =============================================================
// Provision_https — same firmware for every board (tenant key)
//
// Preferred factory path. See README.md in this folder.
//
// 1. Tenant: Devices → Provisioning key → Generate (+ Name prefix / Default profile).
// 2. credentials at top of sketch: PROVISION_KEY + PROVISION_SECRET (same on all units).
// 3. Flash this sketch on every board.
// 4. First air: POST /api/v1/devices/provision with hardwareId.
//    Platform creates device (plan/license limit), returns deviceToken → NVS.
// 5. Later boots skip provision. Use token with BasicTelemetry_mqtt etc.
//
// Name:  DEVICE_NAME → tenant namePrefix+seq → hardwareId
// Profile: PROFILE_NAME → tenant default profile → Default
//
// Never print provisionSecret or deviceToken.
// Code review + static only — not board-verified.
// =============================================================

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <AutoconnectoIsrgRoots.h>
// ---- Enter your Wi-Fi / device credentials below ----
// See README.md in this folder for the full fleet workflow.
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
// Devices → Provisioning key (same values on every board for this tenant).
#define PROVISION_KEY "apk_replace_me"
#define PROVISION_SECRET "aps_replace_me"
// Production default. Override for local / E2E API host if needed.
#define PROVISION_API_BASE "https://api.autoconnecto.in"
// Optional. Empty = esp32-<chip mac> from eFuse.
#define HARDWARE_ID ""
// Optional. Empty = tenant Name prefix (meter001…) or full hardwareId.
// Do not set a fixed DEVICE_NAME in shared fleet firmware — names must be unique.
#define DEVICE_NAME ""
#define DEVICE_TYPE "default"
// Optional. Empty = tenant Default profile, else platform Default.
// Must match an existing profile name in the tenant if set.
#define PROFILE_NAME ""

Preferences prefs;

String hardwareId() {
  String forced = String(HARDWARE_ID);
  forced.trim();
  if (forced.length() >= 4) return forced;
  uint64_t mac = ESP.getEfuseMac();
  char buf[32];
  snprintf(buf, sizeof(buf), "esp32-%04x%08lx",
           (uint16_t)(mac >> 32), (unsigned long)(mac & 0xFFFFFFFFUL));
  return String(buf);
}

String provisionUrl() {
  String base = String(PROVISION_API_BASE);
  base.trim();
  while (base.endsWith("/")) base.remove(base.length() - 1);
  return base + "/api/v1/devices/provision";
}

bool provisionOnce() {
  WiFiClientSecure client;
  client.setCACert(AUTOCONNECTO_ROOT_CA);

  HTTPClient http;
  const String url = provisionUrl();
  if (!http.begin(client, url)) {
    Serial.println("[PROV] http begin failed");
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  String hw = hardwareId();
  String body = String("{\"provisionKey\":\"") + PROVISION_KEY +
                "\",\"provisionSecret\":\"" + PROVISION_SECRET +
                "\",\"hardwareId\":\"" + hw + "\"";
  String dtype = String(DEVICE_TYPE);
  dtype.trim();
  if (dtype.length() > 0) {
    body += String(",\"deviceType\":\"") + dtype + "\"";
  }
  String dname = String(DEVICE_NAME);
  dname.trim();
  if (dname.length() > 0) {
    body += String(",\"name\":\"") + dname + "\"";
  }
  String pname = String(PROFILE_NAME);
  pname.trim();
  if (pname.length() > 0) {
    body += String(",\"profileName\":\"") + pname + "\"";
  }
  body += "}";
  const int status = http.POST(body);
  String resp = http.getString();
  http.end();

  if (status < 200 || status >= 300) {
    Serial.printf("[PROV] HTTP %d\n", status);
    if (resp.indexOf("deviceToken") < 0 && resp.indexOf(PROVISION_SECRET) < 0) {
      Serial.println(resp.substring(0, 160));
    }
    return false;
  }

  int key = resp.indexOf("\"deviceToken\"");
  if (key < 0) {
    Serial.println("[PROV] no deviceToken in body");
    return false;
  }
  int q1 = resp.indexOf('"', key + 13);
  int q2 = resp.indexOf('"', q1 + 1);
  if (q1 < 0 || q2 < 0) return false;
  String token = resp.substring(q1 + 1, q2);
  if (token.length() < 8) return false;

  prefs.begin("ac_prov", false);
  prefs.putString("deviceToken", token);
  prefs.putString("hardwareId", hw);
  prefs.end();
  Serial.printf("[PROV] ok HTTP %d — token stored in NVS (not printed)\n", status);
  Serial.printf("[PROV] hardwareId=%s\n", hw.c_str());
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  prefs.begin("ac_prov", true);
  String existing = prefs.getString("deviceToken", "");
  prefs.end();
  if (existing.length() >= 8) {
    Serial.println("[PROV] token already in NVS — done. Use it in your MQTT sketch.");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(500);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[PROV] Wi-Fi failed");
    return;
  }
  Serial.println("[PROV] Wi-Fi ok — provisioning");
  if (provisionOnce()) {
    Serial.println("[PROV] success");
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  delay(60000);
}
