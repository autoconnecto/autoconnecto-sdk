# basic_telemetry_mqtt (ESP-IDF)

MQTTS telemetry to Autoconnecto — same keys as Arduino `examples/BasicTelemetry_mqtt`.

```bash
idf.py set-target esp32
idf.py menuconfig   # Autoconnecto → SSID, password, device token
idf.py build flash monitor
```

Confirm **Active** + Latest telemetry on the device page.
