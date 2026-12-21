// =============================================================
// ClimateFleet_mqtt — Autoconnecto SDK example
//
// PURPOSE
//   Publish the ClimateFleet Solution telemetry contract over MQTT
//   (connectivity profile P4 — native Wi‑Fi sensor). Same keys as
//   XY-MD02 Modbus path so one dashboard / Solution works for both.
//
// KEYS
//   temperature (°C), humidity (%RH)
//
// Also sends optional health client attributes (Overview diagnostics).
//
// Docs: solutions/climate-fleet · devices/dr154-modbus-mqtt
// =============================================================

#include <AutoconnectoSDK.h>
// ---- Enter your Wi-Fi / device credentials below ----
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define DEVICE_TOKEN "YOUR_DEVICE_TOKEN"

AutoconnectoSDK sdk;

void setup() {
  Serial.begin(115200);
  delay(2000);

  SDKConfig config;
  config.wifiSSID = WIFI_SSID;
  config.wifiPassword = WIFI_PASSWORD;
  config.mqttHost = "mqtt.autoconnecto.in";
  config.mqttPort = 8883;
  config.wssPort = 8084;
  config.deviceToken = DEVICE_TOKEN;
  config.enableWS = true;
  config.enableMQTT = true;
  config.allowInsecureTLS = false;
  config.rootCA = AUTOCONNECTO_ROOT_CA;
  config.enableSerialLogs = true;

  sdk.begin(config);
  Serial.println("[SDK] ClimateFleet_mqtt started");
}

unsigned long lastTelemetry = 0;
unsigned long lastAttrReport = 0;

void loop() {
  sdk.loop();
  unsigned long now = millis();

  if (now - lastTelemetry > 35000) {
    lastTelemetry = now;
    StaticJsonDocument<128> reading;
    reading["temperature"] = 18.0f + (float)(random(0, 140) / 10.0f);
    reading["humidity"] = 35.0f + (float)(random(0, 400) / 10.0f);
    sdk.sendTelemetry(reading);
    Serial.println("[TEL] ClimateFleet keys sent");
  }

  if (now - lastAttrReport > 30000) {
    lastAttrReport = now;
    StaticJsonDocument<128> attrs;
    attrs["freeHeap"] = ESP.getFreeHeap();
    attrs["wifiRSSI"] = WiFi.RSSI();
    attrs["uptime"] = millis() / 1000;
    attrs["sdkVersion"] = 1.0;
    sdk.sendClientAttributes(attrs);
  }

  delay(10);
}
