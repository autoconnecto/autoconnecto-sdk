// =============================================================
// EnergyFleet_mqtt — Autoconnecto SDK example
//
// PURPOSE
//   Publish a useful subset of the EnergyFleet Solution telemetry
//   contract over MQTT (connectivity profile P4 — native meter /
//   simulator). Matches keys used by EnergyFleet widgets / AVH path
//   so Solutions → EnergyFleet works without a DTU on the bench.
//
// KEYS (subset)
//   voltage_l1n, voltage_l2n, voltage_l3n
//   current_l1, current_l2, current_l3
//   frequency_hz, active_power_kw_total
//   energy_kwh_int, energy_kwh_frac
//
// Full Modbus map stays on the AVH + DR154 guide (P1).
// Docs: solutions/energy-fleet · devices/avh-14-m1-modbus-mqtt
// =============================================================

#include <AutoconnectoSDK.h>
// ---- Enter your Wi-Fi / device credentials below ----
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define DEVICE_TOKEN "YOUR_DEVICE_TOKEN"

AutoconnectoSDK sdk;
float energyInt = 1000.0f;
float energyFrac = 0.0f;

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
  Serial.println("[SDK] EnergyFleet_mqtt started");
}

unsigned long lastTelemetry = 0;
unsigned long lastAttrReport = 0;

void loop() {
  sdk.loop();
  unsigned long now = millis();

  if (now - lastTelemetry > 35000) {
    lastTelemetry = now;

    float v1 = 220.0f + (float)(random(0, 200) / 10.0f);
    float v2 = 220.0f + (float)(random(0, 200) / 10.0f);
    float v3 = 220.0f + (float)(random(0, 200) / 10.0f);
    float c1 = 1.0f + (float)(random(0, 100) / 10.0f);
    float c2 = 1.0f + (float)(random(0, 100) / 10.0f);
    float c3 = 1.0f + (float)(random(0, 100) / 10.0f);
    float kw = (v1 * c1 + v2 * c2 + v3 * c3) / 1000.0f;
    energyFrac += kw * (35.0f / 3600.0f);
    if (energyFrac >= 1.0f) {
      energyInt += 1.0f;
      energyFrac -= 1.0f;
    }

    StaticJsonDocument<384> reading;
    reading["voltage_l1n"] = v1;
    reading["voltage_l2n"] = v2;
    reading["voltage_l3n"] = v3;
    reading["current_l1"] = c1;
    reading["current_l2"] = c2;
    reading["current_l3"] = c3;
    reading["frequency_hz"] = 49.8f + (float)(random(0, 40) / 100.0f);
    reading["active_power_kw_total"] = kw;
    reading["energy_kwh_int"] = energyInt;
    reading["energy_kwh_frac"] = energyFrac;
    sdk.sendTelemetry(reading);
    Serial.println("[TEL] EnergyFleet keys sent");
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
