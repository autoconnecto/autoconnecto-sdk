# SDK examples vs Platform (alignment)

**As of:** 18 Dec 2026 (Asia/Calcutta)  
**SDK library:** `library.properties` **1.8.9** (Arduino Library Manager)  
**Platform:** **2.0.30** (AIC)  

The Arduino library is intentionally **MQTT + HTTPS (+ OTA/RPC/attrs)**. Newer platform ingest paths (CoAPS, AMQP, Edge local MQTT) are covered by **standalone examples** or docs — not every path needs a change inside `AutoconnectoSDK` class.

## Covered well (keep; refresh docs when contracts move)

| Platform capability | Example(s) |
|---------------------|------------|
| MQTTS / WSS telemetry | `BasicTelemetry_mqtt`, `AllFunctionTest_*` |
| HTTPS telemetry | `BasicTelemetry_http`, `TelemetryBatch_http` |
| Shared + client attributes | `SwitchControl_*`, `Attributes_*` |
| RPC + command log path | `RPCCommands_*`, `BoardSelfTest_mqtt` |
| OTA fw/sw | `OtaFirmwareUpdate_mqtt`, `OtaSoftwareUpdate_mqtt`, `OtaHealthCheck_mqtt` |
| Fleet provision (preferred) | `Provision_https` |
| Lab claim QR | `Claim_https` (prefer over legacy `esp32-claim`) |
| LTE PPP | `BasicTelemetry_lte_ppp_mqtt`, `AllFunctionTest_lte_ppp_mqtt` |
| Offline buffer / reconnect | `OfflineBuffer_mqtt`, `WatchdogReconnect_mqtt`, `BoardSelfTest` B8 |
| Widget / Solution keys (partial) | `Generator_Monitoring_mqtt`, `Machine_Runtime_mqtt`, `GpsTracker_mqtt`, `WidgetCoverage_mqtt` |
| Modbus/OPC gateway scripts | `examples/integrations/*` |
| ESP-IDF (separate tree) | `extras/esp-idf/*` (when merged) |
| STM32 Arduino templates | `extras/stm32/*` |

## Gaps / stale (priority)

| # | Gap | Platform today | Action |
|---|-----|----------------|--------|
| 1 | **CoAPS** not on `main` README path | Check connectivity → CoAP 5684/5686 | Land `BasicTelemetry_coaps` + docs (wave 1) |
| 2 | **EnergyFleet / ClimateFleet** native MQTT keys | Solutions P4 + Modbus P1 | Add `EnergyFleet_mqtt`, `ClimateFleet_mqtt` (wave 1) |
| 3 | README **version** says 1.7.79 | library 1.8.9 | Fix (wave 1) |
| 4 | Legacy `esp32-claim` (plain HTTP) | Prefer `Claim_https` | Deprecate in README; keep folder for old links |
| 5 | **Edge** store-and-forward | Edge Console / local MQTT | Doc-only pointer to Edge package — not an ESP32 Arduino rewrite |
| 6 | **AMQP** ingest | Check connectivity AMQP tab | Doc + optional tiny script later — not core Arduino |
| 7 | Diagnostics strip keys | Overview health keys | Already in BasicTelemetry; call out in DIAGNOSTICS.md |
| 8 | Raspberry Pi parity | Python package | Mirror CoAPS? low priority; MQTT/HTTP already mirrored |
| 9 | Library Manager release | Platform 2.x features | Tag after wave 1 lands + smoke on board |

## Explicitly out of SDK class (by design)

- Cloud Modbus master (DR154) — platform + DTU, not ESP32 SDK
- Remote serial debug, native CAN/BLE — product deferred
- Full mobile dashboard editor — FE product

## Wave plan

1. **Wave 1 (this branch):** CoAPS example on path, Energy/Climate MQTT key sketches, README version + matrix, docs links.  
2. **Wave 2:** README examples index cleanup; deprecate `esp32-claim` hard; WidgetCoverage keys vs EnergyFleet naming; board-verify CoAPS when board available.  
3. **Wave 3:** Optional AMQP publish script; Edge device-side “publish to local broker” note; Library Manager tag.
