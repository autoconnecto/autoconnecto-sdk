# BasicTelemetry_coaps

ESP32 CoAPS (DTLS PSK) telemetry example for Autoconnecto.

## Port

| Port | Stack | Use |
|------|--------|-----|
| **5686** | DTLS 1.2 `TLS_PSK_WITH_AES_128_CCM_8` | Default for this sketch (ESP32 mbedtls) |
| **5684** | DTLS 1.3 external PSK + Connection ID | Prefer when the client stack supports it |

## Setup

1. Create a device in the app.
2. **Check connectivity → CoAP → Reveal PSK** (identity + 32-char hex key).
3. Edit `WIFI_SSID`, `WIFI_PASSWORD`, `DEVICE_TOKEN`, and the `COAPS_PSK_*` lines at the top of `BasicTelemetry_coaps.ino`.
4. Flash `esp32:esp32:esp32`.

Serial success looks like: `[COAPS] reply code=2.04` then `telemetry ok=1`.

## Path

`POST coaps://api.autoconnecto.in:5686/devices/me/telemetry` with JSON (`Content-Format` 50).

The cloud firewall in front of the API host must allow **UDP 5684** and **UDP 5686** inbound. Guest OS `ufw` alone is not enough when the public IPv4 is provider-NATed.
