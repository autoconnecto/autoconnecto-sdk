# ESP-IDF examples (ESP32) — Autoconnecto

Separate from the **Arduino** library under `examples/`. These are **ESP-IDF** projects that speak the same MQTT/HTTPS device contract — no `AutoconnectoSDK` Arduino class.

> Prefer Arduino (`examples/BasicTelemetry_mqtt`) for the fastest first reading. Use this tree when your product already builds with ESP-IDF.

## Requirements

- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) **v5.1+** (v5.3 recommended)
- ESP32 / ESP32-S3 / ESP32-C3 (or other Wi‑Fi Espressif target your IDF supports)
- Device token from Autoconnecto **Devices → Check connectivity**

## Transport (must match platform)

| Direction | Topic / URL |
|-----------|-------------|
| Telemetry publish | `devices/{token}/telemetry` → `mqtts://mqtt.autoconnecto.in:8883` |
| Client attributes | `devices/{token}/attributes/client` |
| HTTPS telemetry | `POST https://api.autoconnecto.in/api/v1/{token}/telemetry` |

MQTT username **and** client id = device token. Password unused (empty).

TLS: examples use the ESP-IDF **certificate bundle** (`esp_crt_bundle_attach`). For a pinned ISRG-only PEM, see `raspberrypi/ca/isrg_roots.pem` / `src/AutoconnectoIsrgRoots.h`.

Authoritative contracts: `contracts/MQTT_TOPICS.md`, `contracts/PAYLOADS.md`.

## Examples in this folder

| Project | Purpose |
|---------|---------|
| [`basic_telemetry_mqtt`](./basic_telemetry_mqtt/) | MQTTS JSON telemetry (same keys as Arduino BasicTelemetry) |
| [`attributes_health_mqtt`](./attributes_health_mqtt/) | Optional diagnostics keys on client attributes |
| [`basic_telemetry_https`](./basic_telemetry_https/) | HTTPS POST telemetry (no MQTT) |

## Build (any example)

```bash
cd extras/esp-idf/basic_telemetry_mqtt   # or another project
idf.py set-target esp32                  # or esp32s3 / esp32c3
idf.py menuconfig                        # Autoconnecto → Wi-Fi + device token
idf.py build flash monitor
```

Or pass credentials without menuconfig (example):

```bash
idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults" build
# Prefer menuconfig / sdkconfig for secrets — do not commit tokens.
```

## What this is not

- Not indexed by Arduino Library Manager.
- Not a full IDF port of OTA/RPC/shared-attribute restore (start with these three; extend as needed).
- Board verify: **Code review + static only — not board-verified** until run on hardware.

## Related

- Arduino ESP32: repo root `README.md` + `examples/`
- STM32 Arduino templates: `extras/stm32/`
- Customer guide: [ESP32 quick start](https://docs.autoconnecto.in/guide/esp32-quickstart.html)
