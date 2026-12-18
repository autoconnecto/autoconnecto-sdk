# Device diagnostics keys (optional)

Autoconnecto stores whatever the device publishes. The platform Overview **diagnostics strip** (when shipped) only displays known health keys when they are present.

## Client attributes (recommended)

Topic: `devices/{deviceToken}/attributes/client`

| Key | Type | Notes |
|-----|------|-------|
| `wifiRSSI` | number | dBm |
| `freeHeap` | number | bytes |
| `uptime` | number | seconds since boot |
| `sdkVersion` | number or string | firmware / SDK marker |
| `reconnects` | number | optional |

## Reference sketches

- ESP32 Arduino: `examples/BasicTelemetry_mqtt` (health block every 30s)
- ESP-IDF: `extras/esp-idf/attributes_health_mqtt`
- STM32 Arduino template: `extras/stm32/arduino/examples/` (when present on the branch)
