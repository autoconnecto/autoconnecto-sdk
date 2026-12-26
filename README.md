# Autoconnecto Arduino SDK

**ESP32 MQTT / HTTPS client** for the [Autoconnecto](https://www.autoconnecto.in/) IoT platform (India): telemetry, shared and client attributes, RPC, and OTA.

- Quick path: [ESP32 MQTT on the site](https://www.autoconnecto.in/esp32-mqtt) - [Docs quick start](https://docs.autoconnecto.in/guide/esp32-quickstart.html)
- [Arduino Library Manager](https://docs.arduino.cc/libraries/autoconnectosdk/): search **AutoconnectoSDK**
- [PlatformIO Registry](https://registry.platformio.org/libraries/autoconnecto/AutoconnectoSDK): `lib_deps = autoconnecto/AutoconnectoSDK`

**Version:** 1.8.14  
**Platform:** Autoconnecto IoT (cloud app tracks separately, e.g. Platform 2.0.x)  
**Tested board:** ESP32 (ESP32 Arduino core). This is the only architecture in `library.properties`. HTTPS example sketches for ESP8266 and Pico W exist in the repo but have not been run on those boards.
**Transport:** MQTT over WSS (primary) / MQTTS (fallback). Standalone examples also cover **HTTPS** and **CoAPS** (not inside the Arduino class).  
**Alignment:** see [`EXAMPLES_MATRIX.md`](EXAMPLES_MATRIX.md) for examples vs current Platform capabilities.

**Source & updates:** [github.com/autoconnecto/autoconnecto-sdk](https://github.com/autoconnecto/autoconnecto-sdk). Releases are tagged `vX.Y.Z`.

See **[CHANGELOG.md](CHANGELOG.md)** for release notes.

---

## What this SDK does

The Autoconnecto SDK connects your ESP32 to the Autoconnecto IoT platform. Once connected, your device can:

- Send **telemetry** (sensor readings) that appear as realtime charts on your dashboard
- Receive **shared attributes** from the dashboard (e.g. switch state, slider value, voltage limit) and apply them to hardware
- Send **client attributes** back to confirm the applied state - this enables the power-cycle sync mechanism
- Receive **RPC commands** from the dashboard (e.g. reboot, get status, set relay) and reply with a result
- Reconnect automatically after WiFi or broker drops

---

## Transport contracts (authoritative)

- `contracts/MQTT_TOPICS.md`
- `contracts/PAYLOADS.md`

## Other hardware targets

### ESP-IDF (ESP32 native — not Arduino)

Same MQTT/HTTPS device contract as the Arduino library, as **ESP-IDF projects** (separate from Library Manager):

- `extras/esp-idf/README.md`
- Examples: `basic_telemetry_mqtt`, `attributes_health_mqtt`, `basic_telemetry_https`
- Prefer Arduino `examples/` for the fastest first reading; use IDF when your product already builds with ESP-IDF

### STM32 (Arduino core)

If your users start on STM32 boards, begin with the Arduino-core path here:

- `extras/stm32/README.md`

### Linux SBC / gateways (Debian/Ubuntu/OpenWrt/x86)

Installable Python client (MQTT/HTTPS + GPIO; same cloud contract as ESP32) - **not** a local platform edge:

- `python/` - full: `pip install -e "./python[gpio,dotenv]"` (package **`autoconnecto`**)
- Boards: Raspberry Pi 5/4/3/Zero 2 W, Orange Pi 5, Radxa ROCK 5, BeagleBone, Debian gateways
- `raspberrypi/README.md` - examples mirroring ESP32 sketch names
- Docs: [Linux SBC quick start](https://docs.autoconnecto.in/guide/linux-sbc-quickstart.html)
- `examples/integrations/` - gateway/webhook scripts (curl, Python, ChirpStack/TTN)

### Other MCU families (docs)

These notes are not tested boards and they are not library architectures:

- `boards/nrf52/README.md` (Zephyr)
- `boards/rp2040/README.md`

HTTPS sketches `BasicTelemetry_esp8266` and `BasicTelemetry_pico_w_http` are in the repository. They have not been run on an ESP8266 or a Pico W.

## How the attribute feedback loop works (platform USP)

This is what makes Autoconnecto different from a plain MQTT broker:

```
Dashboard user changes Switch widget
        ↓
Platform writes shared attribute  →  devices/<token>/attributes/shared
        ↓
Device receives it via onAttributeUpdate()
        ↓
Device applies value to hardware (relay ON/OFF)
        ↓
Device sends client attribute confirmation  →  devices/<token>/attributes/client
        ↓
Platform stores client attribute
        ↓
Dashboard reads client attribute - confirms hardware state
```

**On power cycle:** the device calls `sdk.requestSharedAttributes()` at startup. The platform sends back all stored shared attributes. `onAttributeUpdate()` fires for each one - the device applies them and sends confirmations. The dashboard stays in sync without any user action.

After a power cycle, the dashboard stays aligned with the hardware because shared attributes are restored and confirmed as client attributes.

---

## Prerequisites

### Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software). Version 2.x recommended.

### ESP32 Board Support
In Arduino IDE: **File → Preferences → Additional boards manager URLs**, add:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```
Then: **Tools → Board → Boards Manager** → search `esp32` → install **esp32 by Espressif Systems**.

### Required libraries

Install from **Sketch → Include Library → Manage Libraries**:

| Library | Author | Purpose |
|---------|--------|---------|
| ArduinoJson | Benoit Blanchon | JSON for attributes and RPC |

The ESP32 Arduino core provides the MQTT client used by this SDK (MQTTS and MQTT-over-WebSocket). No separate PubSub or WebSockets library is required.

### Compatibility (important)

Arduino users can update dependencies independently (Boards Manager / Library Manager). For stable deployments:

- **ESP32 Arduino core**: test upgrades intentionally (this SDK depends on Espressif-s MQTT client, and optional PPP for LTE).
- **ArduinoJson**: major updates can change APIs and memory usage.

This repo includes CI that compiles a representative set of sketches to catch breaking updates early.

---

## Installation

### Option A - Directory Junction (recommended for development)

Run once in PowerShell (Windows):
```powershell
cmd /c mklink /J "$env:USERPROFILE\Documents\Arduino\libraries\AutoconnectoSDK" "C:\path\to\autoconnecto\sdk"
```

Any SDK changes you make are immediately visible to Arduino IDE. Restart Arduino IDE after creating the junction.

### Option B - Copy folder

Copy the entire `sdk/` folder to:
```
Windows:  Documents\Arduino\libraries\AutoconnectoSDK\
macOS:    ~/Documents/Arduino/libraries/AutoconnectoSDK/
Linux:    ~/Arduino/libraries/AutoconnectoSDK/
```

Restart Arduino IDE.

### Option C - Arduino Library Manager

The library is listed in the Arduino Library Manager. In Arduino IDE: **Sketch > Include Library > Manage Libraries**, search **AutoconnectoSDK**, install.

Listing: [docs.arduino.cc/libraries/autoconnectosdk](https://docs.arduino.cc/libraries/autoconnectosdk/)

### Option D - PlatformIO

```ini
lib_deps = autoconnecto/AutoconnectoSDK
```

Listing: [registry.platformio.org/libraries/autoconnecto/AutoconnectoSDK](https://registry.platformio.org/libraries/autoconnecto/AutoconnectoSDK)

Maintainers: see **`ARDUINO_LIBRARY_MANAGER.md`** for `arduino-lint` and the registry update path.

---

## Quick Start

```cpp
#include <AutoconnectoSDK.h>

AutoconnectoSDK sdk;

// Called when dashboard writes a shared attribute
void onAttributeUpdate(const String& key, float value) {
  if (key == "channel1") {
    digitalWrite(RELAY_PIN, value > 0.5 ? HIGH : LOW);
    sdk.sendClientAttribute("channel1", value > 0.5 ? 1.0 : 0.0); // confirm back
  }
}

// Called when an RPC command arrives from the dashboard
void onRPC(const String& method, JsonObject payload) {
  if (method == "reboot") {
    StaticJsonDocument<64> reply;
    reply["success"] = true;
    sdk.replyRPC(reply);
    delay(1000);
    ESP.restart();
  }
}

void setup() {
  SDKConfig config;
  config.wifiSSID        = "YOUR_WIFI";
  config.wifiPassword    = "YOUR_PASSWORD";
  config.mqttHost        = "mqtt.autoconnecto.in";
  config.mqttPort        = 8883;
  config.wssPort         = 8084;
  config.deviceToken     = "YOUR_DEVICE_TOKEN"; // set at the top of your sketch
  config.enableWS        = true;
  config.enableMQTT      = true;
  config.allowInsecureTLS = false;
  config.rootCA          = AUTOCONNECTO_ROOT_CA; // macro in AutoconnectoIsrgRoots.h (included via SDK)

  sdk.onAttributeUpdate(onAttributeUpdate);
  sdk.onRPC(onRPC);
  sdk.begin(config);
  sdk.requestSharedAttributes(); // restore state after power cycle
}

void loop() {
  sdk.loop(); // must be called frequently - never delay() > 50ms
  sdk.sendTelemetry("temperature", 25.4);
  delay(10);
}
```

---

## Configuration reference (`SDKConfig`)

| Field | Type | Required | Description |
|---|---|---|---|
| `wifiSSID` | `String` | Yes | WiFi network name |
| `wifiPassword` | `String` | Yes | WiFi password |
| `wifiJoinStrongest` | `bool` | No | `true` (default): scan every channel and join the strongest access point. `false`: first match found. |
| `wifiConnectTimeoutMs` | `unsigned long` | No | Give up the Wi-Fi join after this long. Default `15000` (15 s). |
| `mqttWifiRefreshEveryFailures` | `uint8_t` | No | After this many failed MQTT reconnects (default `3`), or when the link is down, rejoin Wi‑Fi / re-attach LTE for fresh DNS. `0` = never. |
| `mqttRestartAfterDisconnectMs` | `unsigned long` | No | If MQTT stays down this long, `esp_restart()`. Default `180000` (3 min). `0` = never. |
| `mqttHost` | `String` | Yes | Broker hostname e.g. `mqtt.autoconnecto.in` |
| `mqttPort` | `int` | Yes | MQTTS port, usually `8883` |
| `wssPort` | `int` | Yes | MQTT-over-WSS port. Default `8084` |
| `deviceToken` | `String` | Yes | Device token from Autoconnecto platform |
| `enableWS` | `bool` | No | Use WSS as primary transport (default `true`) |
| `enableMQTT` | `bool` | No | Use MQTTS as fallback (default `true`) |
| `allowInsecureTLS` | `bool` | No | Skip cert verification - only for local dev |
| `rootCA` | `const char*` | No | PEM root CA bundle for TLS. Default: `AUTOCONNECTO_ROOT_CA` (macro in `src/AutoconnectoIsrgRoots.h`, included by `AutoconnectoSDK.h`). ISRG Root X1 + X2; chain valid if it terminates at **any** root in the bundle. |
| `enableSerialLogs` | `bool` | No | Print SDK logs to Serial |

---

## API reference

### Lifecycle

```cpp
sdk.begin(config);       // connect WiFi, start MQTT, register callbacks
sdk.loop();              // must run every iteration - handles keepalive and incoming messages
bool ok = sdk.connected(); // true if transport is active
```

### Telemetry

Plan `min_telemetry_interval_sec` applies per device (Free **30s**, Hobby 10s, Starter 5s, Growth/Enterprise 1s). Each `sendTelemetry` call is one reading. Prefer **one JsonDocument** with all keys per interval - back-to-back calls in the same second drop every key after the first.

```cpp
// Preferred: one message, all keys
StaticJsonDocument<256> doc;
doc["temperature"] = 25.4f;
doc["humidity"] = 65.0f;
doc["voltage1"] = 230.0f;
sdk.sendTelemetry(doc);

// Also valid: one key (still counts as one reading against the interval)
sdk.sendTelemetry("temperature", 25.4f);
```

### Client Attributes (device ? platform)

```cpp
// Single value (float only)
sdk.sendClientAttribute("firmwareVersion", 1.01f);

// Multiple values
StaticJsonDocument<128> attrs;
attrs["freeHeap"] = ESP.getFreeHeap();
attrs["uptime"]   = millis() / 1000;
sdk.sendClientAttributes(attrs);
```

### Shared Attributes (platform ? device)

```cpp
// Request all shared attributes (call at startup and on reconnect)
sdk.requestSharedAttributes();

// Request specific keys only
sdk.requestSharedAttributes("channel1,channel2,slider1");
```

Responses arrive via `onAttributeUpdate()` callback.

### RPC

```cpp
// Reply to an RPC call with a JSON document
StaticJsonDocument<128> reply;
reply["success"] = true;
reply["value"]   = 42;
sdk.replyRPC(reply);

// Reply with a simple boolean
sdk.replyRPC(true);
```

Always call `sdk.replyRPC()` inside your `onRPC` handler - even for unknown methods. Never drop an RPC silently.

### Transport status

```cpp
String transport = sdk.activeTransport(); // "WSS" or "MQTTS" or ""
bool usingWSS    = sdk.isUsingWSS();
bool usingMQTTS  = sdk.isUsingMQTTS();
```

---

## Callbacks

```cpp
// Shared attribute received (from dashboard or requestSharedAttributes response)
sdk.onAttributeUpdate([](const String& key, float value) {
  // apply to hardware, then confirm via sendClientAttribute
});

// RPC command received from dashboard
sdk.onRPC([](const String& method, JsonObject payload) {
  // payload contains: method, params, requestId
  // access params: payload["params"]["yourKey"]
  // always call sdk.replyRPC()
});

// Connection state changed
sdk.onConnect([](bool connected) {
  sdk.requestSharedAttributes(); // re-sync on every reconnect
});

sdk.onDisconnect([](bool connected) {
  // log or set LED indicator
});
```

---

## RPC payload format

When the dashboard sends an RPC command, the `onRPC` callback receives:

- `method` - the method name string (e.g. `"reboot"`, `"getStatus"`)
- `payload` - full JsonObject including `params` and `requestId`

```cpp
void onRPC(const String& method, JsonObject payload) {
  JsonObject params = payload["params"].as<JsonObject>();

  if (method == "setValue") {
    const char* key = params["key"] | "";
    float val       = params["value"] | 0.0f;
    sdk.sendClientAttribute(String(key), val);
    StaticJsonDocument<64> reply;
    reply["success"] = true;
    sdk.replyRPC(reply);
  }
}
```

---

## Critical rules

1. **Call `sdk.loop()` every iteration.** Never `delay()` more than ~50ms in the main loop. Long delays starve the MQTT keepalive and cause disconnects.

2. **Always call `sdk.replyRPC()`.** If an RPC has no reply the dashboard times out waiting. Reply with `{"success": false, "message": "Unknown method"}` for unhandled methods.

3. **Confirm every shared attribute via `sendClientAttribute()`.** The dashboard reads client attributes to confirm hardware state. Without confirmation, Switch/Slider widgets show stale state.

4. **Call `sdk.requestSharedAttributes()` on connect and reconnect.** This rebuilds device state from the platform after power cycles and reconnects.

---

## Connectivity guide

See **[CONNECTIVITY.md](CONNECTIVITY.md)** for HTTP batch, gateway relay, generic/LoRa webhooks, and WebSocket. Server-side webhook samples (curl, Python, ChirpStack/TTN JSON) are under **`examples/integrations/`**.

## Examples

**Matching dashboards:** many sketches have a Solution titled **`SDK - <example folder>`**. Search Solutions for `SDK`.

**Credentials:** edit the `#define WIFI_SSID`, `#define WIFI_PASSWORD`, and `#define DEVICE_TOKEN` lines right at the top of each `.ino` sketch (no separate `secrets.h` file required). Never commit real credentials.

**Alignment:** [`EXAMPLES_MATRIX.md`](EXAMPLES_MATRIX.md) · **ESP-IDF:** [`extras/esp-idf/`](extras/esp-idf/README.md) · **STM32:** [`extras/stm32/`](extras/stm32/README.md)

**ESP-IDF (not Arduino):** see [`extras/esp-idf/`](extras/esp-idf/README.md) for MQTTS / HTTPS starter projects with the same keys and topics.

### Pick by job

| Job | Start here |
|-----|------------|
| First reading (MQTT) | `BasicTelemetry_mqtt` |
| First reading (HTTPS) | `BasicTelemetry_http` |
| First reading (CoAPS / UDP) | `BasicTelemetry_coaps` |
| ClimateFleet keys (P4) | `ClimateFleet_mqtt` |
| EnergyFleet keys (P4) | `EnergyFleet_mqtt` |
| Fleet factory onboard | `Provision_https` |
| Lab QR claim | `Claim_https` (not deprecated `esp32-claim`) |
| Switch / slider sync | `SwitchControl_mqtt` |
| RPC + board verify | `BoardSelfTest_mqtt` / `RPCCommands_mqtt` |
| OTA | `OtaFirmwareUpdate_mqtt` |
| Offline single board | `OfflineBuffer_mqtt` |
| Site Edge box (LAN MQTT) | MQTT host = Edge LAN IP port **18883** (see Edge docs) |
| AMQP (on-prem only) | `examples/integrations/amqp_publish_telemetry.py` |

Naming: `*_mqtt` uses `AutoconnectoSDK`; `*_http` is device-token REST (install the library for `AutoconnectoIsrgRoots.h`). Folder name matches the `.ino` basename.

### `BasicTelemetry_mqtt` / `BasicTelemetry_http` / `BasicTelemetry_coaps`
- MQTT: `examples/BasicTelemetry_mqtt/BasicTelemetry_mqtt.ino`
- HTTPS: `examples/BasicTelemetry_http/BasicTelemetry_http.ino`
- CoAPS: `examples/BasicTelemetry_coaps/` — DTLS PSK (default UDP **5686**; prefer **5684** when the stack supports DTLS 1.3). Not part of the Arduino MQTT class. See example README.

Start here. Sends the same telemetry keys (and MQTT/HTTPS send periodic client health attributes). No shared-attribute control, no RPC.

### `ClimateFleet_mqtt` / `EnergyFleet_mqtt`
- `examples/ClimateFleet_mqtt/` — `temperature`, `humidity` (Solutions → ClimateFleet / P4 native MQTT)
- `examples/EnergyFleet_mqtt/` — voltage / current / Hz / kW / energy keys (Solutions → EnergyFleet / P4). Full Modbus map remains AVH + DR154 (P1).

### `Generator_Monitoring_mqtt`
- `examples/Generator_Monitoring_mqtt/Generator_Monitoring_mqtt.ino`

Simulated diesel generator telemetry using the **`gen_*`** key contract for the dashboard **Generator Monitoring** widget (`generatorMonitoring`). Cycles stopped ? starting ? running ? fault with realistic electrical and engine fields.

### `Machine_Runtime_mqtt`
- `examples/Machine_Runtime_mqtt/Machine_Runtime_mqtt.ino`
- Contract: [`MACHINE_RUNTIME.md`](MACHINE_RUNTIME.md)

Factory machine current telemetry for the dashboard **Machine Fleet** widget (`machineFleetRuntime`). Publishes `machine_current_a` (amps) from ESP32 + PZEM; load thresholds are set in the widget and stored on the platform (SERVER attributes). Optional **Brevo email reports** (test, save & send, scheduled) are configured in the widget panel - see [`MACHINE_RUNTIME.md`](MACHINE_RUNTIME.md). Assign each device to a ZONE under your SITE/AREA asset tree before scoping the widget.

### `SwitchControl_mqtt` / `SwitchControl_http`
- MQTT: `examples/SwitchControl_mqtt/SwitchControl_mqtt.ino`
- HTTPS: `examples/SwitchControl_http/SwitchControl_http.ino`

Full attribute feedback loop (Switch, SliderControl, AttributeControlCard). HTTPS polls shared attributes (`GET .../attributes/flat?scope=SHARED`) instead of MQTT push.

### `RPCCommands_mqtt` / `RPCCommands_http`
- MQTT: `examples/RPCCommands_mqtt/RPCCommands_mqtt.ino`
- HTTPS: `examples/RPCCommands_http/RPCCommands_http.ino`

MQTT: RPC from the dashboard (`ping`, `getStatus`, `getConfig`, `getDiagnostics`, `relay_set`, `setValue`, `reset`, `reboot`, `telemetry_burst`) with mandatory `replyRPC()`. HTTPS: same telemetry and client attributes as the MQTT sketch; **dashboard RPC is not delivered over device-token HTTPS** - see the `RPCCommands_http` header comment.

### `AllFunctionTest_mqtt` / `AllFunctionTest_http`
- MQTT: `examples/AllFunctionTest_mqtt/AllFunctionTest_mqtt.ino`
- HTTPS: `examples/AllFunctionTest_http/AllFunctionTest_http.ino`

### `TelemetryBatch_mqtt`
- `examples/TelemetryBatch_mqtt/TelemetryBatch_mqtt.ino`

Buffers telemetry locally and then flushes by sending N individual MQTT publishes sequentially (MQTT ingress is per-message JSON object; there is no single batch payload contract).

### `TelemetryBatch_http`
- `examples/TelemetryBatch_http/TelemetryBatch_http.ino`

Posts multiple samples in one request to `POST /api/v1/{token}/telemetry/batch` (max 100 items).

### `WatchdogReconnect_mqtt`
- `examples/WatchdogReconnect_mqtt/WatchdogReconnect_mqtt.ino`

### OTA firmware update

- MQTT: `examples/OtaFirmwareUpdate_mqtt/OtaFirmwareUpdate_mqtt.ino`

### `BoardSelfTest_mqtt`
- `examples/BoardSelfTest_mqtt/BoardSelfTest_mqtt.ino`
- Board verify sketch: shared/client attrs echo, RPC replies, OTA state lines, forced reconnect (`drop_network`), router outage recovery (BOARD_VERIFY **B8**). Serial tags: `[ATTR]`, `[RPC]`, `[TEL]`, `[NET]`, `[OTA-STATE]`. `drop_network` ACKs, drops Wi-Fi for 20 s, then connects again if the link is down. HTTP examples do the same in `loop()`: if not connected, connect. MQTT examples recover in `sdk.loop()`.

### `OfflineBuffer_mqtt`
- `examples/OfflineBuffer_mqtt/OfflineBuffer_mqtt.ino`
- Queues readings in RAM/LittleFS while MQTT is down, flushes with original `ts` after reconnect.

### `Provision_https` (preferred factory path)
- `examples/Provision_https/` — see **`README.md`** there for the full workflow
- Same firmware for every board. Tenant **Devices → Provisioning key** (+ optional **Name prefix** `meter001…` and **Default profile**). First air: `POST /api/v1/devices/provision` → unique `deviceToken` in NVS (`ac_prov`). Plan/license limits apply. Idempotent per `hardwareId`. Not board-verified yet.

### `Claim_https`
- `examples/Claim_https/Claim_https.ino`
- HTTPS claim-code handoff with root CA; stores `deviceToken` in NVS. Lab / one-off path. Prefer `Provision_https` for fleets.
- Legacy: `examples/esp32-claim/` (plain HTTP) — **deprecated**; use `Claim_https`.

### `DeepSleep_http`
- `examples/DeepSleep_http/DeepSleep_http.ino`
- Wake ? HTTPS telemetry ? deep sleep. Raise the device inactivity timeout above `SLEEP_SEC`.

### `GpsTracker_mqtt`
- `examples/GpsTracker_mqtt/GpsTracker_mqtt.ino`
- Publishes `latitude`, `longitude`, `speed_kmh`, `ignition`, `fuel_volume_l` for trips, geofences and fuel.

### `Attributes_ClientVsShared_mqtt`
- `examples/Attributes_ClientVsShared_mqtt/Attributes_ClientVsShared_mqtt.ino`
- Shared attrs (cloud desired) vs client attrs (device-reported confirmation), with `requestSharedAttributes()` on connect.

### `HttpControlPoll_http`
- `examples/HttpControlPoll_http/HttpControlPoll_http.ino`
- HTTP-only control: poll `attributes/flat?scope=SHARED`, apply, POST client confirmation (no server push over HTTPS).
- Docs: **[OTA.md](OTA.md)** (chunked HTTPS API for non-ESP32 devices)

If the device stays disconnected for too long, restarts the ESP32 to recover from wedged network states.

### `GatewayRelay_http`
- `examples/GatewayRelay_http/GatewayRelay_http.ino`

Gateway hub publishes child telemetry using `childDeviceId` + gateway token. Requires gateway + child devices configured in the platform.

### Integration webhooks (scripts, not Arduino)
- `examples/integrations/README.md` - generic, ChirpStack, and TTN samples (`*.sh`, `*.py`, sample JSON bodies).

### Raspberry Pi / Linux SBC (Python)

Install: **[`python/`](python/README.md)** (`pip install -e ./python`). Examples: **[`raspberrypi/`](raspberrypi/README.md)**. Not part of Arduino Library Manager.

### `AllFunctionTest_lte_ppp_mqtt` (optional - LTE / EC200)
- Same AllFunctions behaviour over **LTE PPP** (Quectel EC200, UART 16/17).
- **Does not change default WiFi builds** - enable with `build_opt.h` in the sketch folder.
- See **[LTE_PPP_EC200.md](LTE_PPP_EC200.md)** (ESP32 core **3.x**, no TinyGSM).

### `BasicTelemetry_lte_ppp_mqtt` (optional - LTE / EC200)
- Minimal LTE PPP + MQTTS publish to validate modem bring-up first.
- `examples/BasicTelemetry_lte_ppp_mqtt/BasicTelemetry_lte_ppp_mqtt.ino`

Reference combining telemetry, attributes, and (on MQTT only) RPC. HTTPS matches MQTT for keys, relays, polling, and timing of telemetry + client health posts; RPC requires the MQTT sketch or a JWT command API.

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Can't compile - `AutoconnectoSDK.h` not found | Library not installed | See Installation section |
| Connects but attributes not updating | `delay()` too long in loop | Replace with `delay(10)` |
| Switch widget shows stale state after device reboot | Not calling `requestSharedAttributes()` at startup | Add `sdk.requestSharedAttributes()` in `setup()` after `sdk.begin()` |
| RPC times out on dashboard | Not calling `sdk.replyRPC()` | Always reply, even for unknown methods |
| TLS error at connection | Wrong root CA or insecure broker | Set `config.allowInsecureTLS = true` for local testing |
| Device disconnects every ~60s | MQTT keepalive not being serviced | Ensure `sdk.loop()` runs at least every 50ms |

---

## MQTT topic map (internal reference)

| Direction | Topic | Purpose |
|---|---|---|
| Device ? Platform | `devices/{token}/telemetry` | Sensor readings |
| Device ? Platform | `devices/{token}/attributes/client` | Client attribute updates |
| Device ? Platform | `devices/{token}/attributes/shared/request` | Request shared attributes |
| Device ? Platform | `devices/{token}/rpc/response/{requestId}` | RPC reply |
| Platform ? Device | `devices/{token}/attributes/shared` | Live shared attribute push |
| Platform ? Device | `devices/{token}/attributes/shared/response` | Response to attribute request |
| Platform ? Device | `devices/{token}/rpc/request/{requestId}` | Incoming RPC command |

