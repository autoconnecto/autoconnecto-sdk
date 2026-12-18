# attributes_health_mqtt (ESP-IDF)

Publishes optional health keys on `devices/{token}/attributes/client`:
`wifiRSSI`, `freeHeap`, `uptime`, `sdkVersion`.

```bash
idf.py set-target esp32
idf.py menuconfig
idf.py build flash monitor
```

See customer docs **Device diagnostics** when that page is published; keys match Arduino BasicTelemetry health attributes.
