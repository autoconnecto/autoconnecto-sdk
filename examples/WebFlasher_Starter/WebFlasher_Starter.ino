// =============================================================
// WebFlasher_Starter — Autoconnecto SDK
//
// Browser-flashable ESP32 starter firmware:
//   1. Flash via Chrome Web Serial (`esp-web-tools`)
//   2. Provision Wi-Fi + Device Token over USB Serial (115200 baud)
//      stored persistently in NVS (`Preferences`)
//   3. Connects to mqtt.autoconnecto.in (TLS 8883 / WSS 8084)
//      and publishes starter telemetry every 35s + syncs `relay_1`
// =============================================================

#include <AutoconnectoSDK.h>
#include <ArduinoJson.h>
#include <Preferences.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

AutoconnectoSDK sdk;
Preferences prefs;

String cfgWifiSsid;
String cfgWifiPass;
String cfgToken;
String cfgMqttHost = "mqtt.autoconnecto.in";

bool isConfigured = false;
bool sdkStarted = false;
unsigned long lastTelemetry = 0;
unsigned long lastAttrReport = 0;
unsigned long lastWaitingLog = 0;
String serialLine;

void onSharedAttr(const String& key, float value) {
  if (key == "relay_1" || key == "pump_on") {
    bool on = value > 0.5f;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    Serial.printf("[ATTR] %s = %s\n", key.c_str(), on ? "ON" : "OFF");
  }
}

void onConnectionChange(bool connected) {
  Serial.printf("[MQTT] %s (%s)\n", connected ? "CONNECTED" : "DISCONNECTED", sdk.activeTransport().c_str());
  if (connected) {
    sdk.requestSharedAttributes("relay_1,pump_on");
  }
}

String maskTokenHint(const String& tok) {
  if (tok.length() <= 8) return "***";
  return tok.substring(0, 4) + "..." + tok.substring(tok.length() - 4);
}

void processSerialLine(const String& line) {
  if (!line.startsWith("{")) return;

  JsonDocument req;
  DeserializationError err = deserializeJson(req, line);
  if (err) {
    Serial.printf("{\"ok\":false,\"error\":\"invalid_json:%s\"}\n", err.c_str());
    return;
  }

  String cmd = req["cmd"] | "";
  if (cmd == "ping") {
    JsonDocument res;
    res["ok"] = true;
    res["event"] = "pong";
    res["configured"] = isConfigured;
    res["connected"] = sdkStarted ? sdk.connected() : false;
    res["transport"] = sdkStarted ? sdk.activeTransport() : "unconfigured";
    res["ssid"] = cfgWifiSsid;
    res["tokenHint"] = isConfigured ? maskTokenHint(cfgToken) : "";
    serializeJson(res, Serial);
    Serial.println();
    return;
  }

  if (cmd == "configure") {
    String nextSsid = req["wifiSsid"] | "";
    String nextPass = req["wifiPassword"] | "";
    String nextToken = req["deviceToken"] | "";
    String nextHost = req["mqttHost"] | "mqtt.autoconnecto.in";

    nextSsid.trim();
    nextToken.trim();
    nextHost.trim();
    if (nextHost.isEmpty()) nextHost = "mqtt.autoconnecto.in";

    if (nextSsid.isEmpty() || nextToken.isEmpty()) {
      Serial.println("{\"ok\":false,\"error\":\"wifiSsid and deviceToken are required\"}");
      return;
    }

    prefs.begin("autoconnecto", false);
    prefs.putString("ssid", nextSsid);
    prefs.putString("pass", nextPass);
    prefs.putString("token", nextToken);
    prefs.putString("host", nextHost);
    prefs.end();

    Serial.println("{\"ok\":true,\"event\":\"configured\",\"rebooting\":true}");
    Serial.flush();
    delay(300);
    ESP.restart();
    return;
  }

  if (cmd == "reset") {
    prefs.begin("autoconnecto", false);
    prefs.clear();
    prefs.end();
    Serial.println("{\"ok\":true,\"event\":\"reset\",\"rebooting\":true}");
    Serial.flush();
    delay(300);
    ESP.restart();
    return;
  }

  Serial.println("{\"ok\":false,\"error\":\"unknown_cmd\"}");
}

void handleSerialCommands() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      serialLine.trim();
      if (serialLine.length() > 0) {
        processSerialLine(serialLine);
      }
      serialLine = "";
    } else if (serialLine.length() < 512) {
      serialLine += c;
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  delay(800);

  prefs.begin("autoconnecto", true);
  cfgWifiSsid = prefs.getString("ssid", "");
  cfgWifiPass = prefs.getString("pass", "");
  cfgToken = prefs.getString("token", "");
  cfgMqttHost = prefs.getString("host", "mqtt.autoconnecto.in");
  prefs.end();

  isConfigured = !cfgWifiSsid.isEmpty() && !cfgToken.isEmpty();

  if (!isConfigured) {
    Serial.println("{\"ok\":true,\"event\":\"waiting_config\"}");
    return;
  }

  SDKConfig config;
  config.wifiSSID = cfgWifiSsid.c_str();
  config.wifiPassword = cfgWifiPass.c_str();
  config.mqttHost = cfgMqttHost.c_str();
  config.mqttPort = 8883;
  config.wssPort = 8084;
  config.deviceToken = cfgToken.c_str();
  config.enableWS = true;
  config.enableMQTT = true;
  config.allowInsecureTLS = false;
  config.rootCA = AUTOCONNECTO_ROOT_CA;
  config.enableSerialLogs = true;

  sdk.onAttributeUpdate(onSharedAttr);
  sdk.onConnect(onConnectionChange);
  sdk.begin(config);
  sdkStarted = true;

  Serial.println("[SDK] WebFlasher_Starter started");
}

void loop() {
  handleSerialCommands();

  unsigned long now = millis();
  if (!isConfigured) {
    if (now - lastWaitingLog > 5000) {
      lastWaitingLog = now;
      Serial.println("{\"ok\":true,\"event\":\"waiting_config\"}");
    }
    delay(20);
    return;
  }

  sdk.loop();

  if (now - lastTelemetry > 35000) {
    lastTelemetry = now;
    JsonDocument reading;
    reading["temperature"] = 24.0f + (float)(random(0, 120)) / 10.0f;
    reading["humidity"] = 45.0f + (float)(random(0, 300)) / 10.0f;
    reading["current"] = 2.0f + (float)(random(0, 80)) / 10.0f;
    reading["power"] = 450.0f + (float)random(0, 400);
    reading["voltage1"] = 228.0f + (float)(random(0, 120)) / 10.0f;
    reading["voltage2"] = 229.0f + (float)(random(0, 120)) / 10.0f;
    reading["voltage3"] = 227.0f + (float)(random(0, 120)) / 10.0f;
    sdk.sendTelemetry(reading);
    Serial.println("[TEL] Sent telemetry");
  }

  if (now - lastAttrReport > 30000) {
    lastAttrReport = now;
    JsonDocument attrs;
    attrs["freeHeap"] = ESP.getFreeHeap();
    attrs["wifiRSSI"] = WiFi.RSSI();
    attrs["uptime"] = millis() / 1000;
    attrs["firmware"] = "webflasher-starter-1.0";
    sdk.sendClientAttributes(attrs);
  }

  delay(10);
}
