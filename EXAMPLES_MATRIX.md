# SDK examples vs Platform (alignment)

**As of:** 18 Dec 2026 (Asia/Calcutta)  
**SDK library:** `library.properties` **1.8.10**  
**Platform:** **2.0.30** (AIC)  

The Arduino library is intentionally **MQTT + HTTPS (+ OTA/RPC/attrs)**. CoAPS, AMQP, and Edge LAN MQTT are covered by **standalone examples / docs**.

## Covered

| Platform capability | Example(s) |
|---------------------|------------|
| MQTTS / WSS telemetry | `BasicTelemetry_mqtt`, `AllFunctionTest_*` |
| HTTPS telemetry | `BasicTelemetry_http`, `TelemetryBatch_http` |
| CoAPS (DTLS PSK) | `BasicTelemetry_coaps` |
| ClimateFleet / EnergyFleet P4 keys | `ClimateFleet_mqtt`, `EnergyFleet_mqtt` |
| Shared + client attributes | `SwitchControl_*`, `Attributes_*` |
| RPC + command log | `RPCCommands_*`, `BoardSelfTest_mqtt` |
| OTA fw/sw | `Ota*` |
| Fleet provision | `Provision_https` |
| Lab claim | `Claim_https` (`esp32-claim` **deprecated**) |
| LTE PPP | `*_lte_ppp_mqtt` |
| Offline / reconnect | `OfflineBuffer_mqtt`, `WatchdogReconnect_mqtt`, B8 |
| Widget palette | `WidgetCoverage_mqtt` (+ EnergyFleet `active_power_kw_total` alias) |
| Modbus/OPC scripts | `examples/integrations/*` |
| AMQP (on-prem) | `examples/integrations/amqp_publish_telemetry.py` |
| ESP-IDF | `extras/esp-idf/*` |
| STM32 Arduino templates | `extras/stm32/*` |

## Board verify

| Item | Status |
|------|--------|
| CoAPS `BasicTelemetry_coaps` | **Blocked (founder: no board)** this ship — Code review + static only — not board-verified |
| Energy/Climate MQTT sketches | Code review + static only — not board-verified |
| Core MQTT/attrs/RPC/OTA | Existing BOARD_VERIFY rows; re-run when library behaviour changes |

## Edge note (device side)

Point the board MQTT host at the **Edge box LAN IP**, port **`18883`** (default), with the same Autoconnecto **device token**. Edge store-and-forward owns the WAN; the sketch stays a normal MQTT client. Without a site box, use `OfflineBuffer_mqtt` on the ESP32 alone. Docs: customer guide **Edge offline gateway**.

## Waves

1. **Done:** CoAPS, Climate/Energy P4, README version, matrix  
2. **Done:** Pick-by-job index, `esp32-claim` DEPRECATED.md, WidgetCoverage EnergyFleet alias  
3. **Done:** AMQP script, Edge note, library **1.8.10** tag  

## Out of SDK class

Cloud Modbus master (DR154), Edge protocol pollers, CAN/BLE, remote debug, mobile dashboard editor.
