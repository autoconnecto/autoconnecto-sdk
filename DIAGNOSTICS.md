# Device diagnostics keys (optional)

Autoconnecto stores whatever the device publishes. The platform Overview **diagnostics strip** only displays known health keys when they are present. Missing keys stay blank.

## Client attributes (recommended)

Topic: `devices/{deviceToken}/attributes/client`

| Key | Type | Notes |
|-----|------|-------|
| `wifiRSSI` | number | dBm (ESP32: `WiFi.RSSI()`) |
| `freeHeap` | number | bytes |
| `uptime` | number | seconds since boot |
| `sdkVersion` | number or string | firmware / SDK marker |
| `reconnects` | number | optional MQTT reconnect counter |

Aliases accepted by the app strip: `wifi_rssi` / `rssi`, `free_heap`, `uptime_s`, `fw_version` / `sw_version`.

## Reference sketches

- ESP32 Arduino: `examples/BasicTelemetry_mqtt` already publishes the first four keys every 30s.
- ESP-IDF: `extras/esp-idf/attributes_health_mqtt`
- STM32 Arduino template: `extras/stm32/arduino/examples/AttributesHealth_mqtt`

Customer guide: docs `devices/device-diagnostics.md`.
