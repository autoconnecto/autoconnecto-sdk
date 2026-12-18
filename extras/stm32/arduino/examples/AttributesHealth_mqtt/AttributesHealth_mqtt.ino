// =============================================================
// STM32 Arduino-core template — AttributesHealth_mqtt
//
// Goal: publish the same *optional* diagnostics keys the ESP32
// BasicTelemetry_mqtt sketch uses as CLIENT attributes:
//   wifiRSSI, freeHeap, uptime, sdkVersion
//
// Topics (same as ESP32 SDK):
//   devices/{token}/attributes/client
//
// This is a TEMPLATE: wire your STM32 core's network + TLS + MQTT
// clients (Ethernet preferred). Prove TLS with HTTPS healthz first.
//
// Platform Overview shows these keys when present — it does not
// invent values. See docs: devices/device-diagnostics.md
// =============================================================

// #include <Ethernet.h>
// #include <PubSubClient.h>
// #include <YourTlsClient.h>

static const char* DEVICE_TOKEN = "YOUR_DEVICE_TOKEN";
static const char* MQTT_HOST    = "mqtt.autoconnecto.in";
static const int   MQTT_PORT    = 8883;

String clientAttrTopic() {
  return String("devices/") + DEVICE_TOKEN + "/attributes/client";
}

bool mqttConnect() {
  // username = clientId = DEVICE_TOKEN (matches ESP32 SDK)
  return false; // TODO: connect with TLS
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("[STM32] AttributesHealth_mqtt template");
  if (!mqttConnect()) {
    Serial.println("[MQTT] connect failed (template)");
  }
}

unsigned long lastAttr = 0;

void loop() {
  // mqtt.loop();

  unsigned long now = millis();
  if (now - lastAttr > 30000) {
    lastAttr = now;

    // Prefer real RSSI / heap APIs from your core when available.
    long rssi = -70;           // placeholder
    unsigned long freeHeap = 0; // placeholder
    unsigned long uptimeSec = now / 1000;

    String payload =
      String("{") +
      "\"wifiRSSI\":" + String(rssi) + "," +
      "\"freeHeap\":" + String(freeHeap) + "," +
      "\"uptime\":" + String(uptimeSec) + "," +
      "\"sdkVersion\":1.0" +
      "}";

    // mqtt.publish(clientAttrTopic().c_str(), payload.c_str(), false);
    Serial.println("[ATTR] (template) would publish: " + payload);
  }

  delay(10);
}
