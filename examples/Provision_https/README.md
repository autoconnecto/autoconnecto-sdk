# Provision_https — factory auto-provision (preferred)

Same firmware image on every board. The tenant generates **one** provisioning key + secret. On first air each board registers with its unique `hardwareId`; the platform creates the device (plan / license limit enforced), returns a unique `deviceToken`, and the sketch stores that token in NVS.

Prefer this over `Claim_https` for fleets. Lab one-offs may still use claim codes.

**Status:** code review + static only — not board-verified yet.

## What the platform decides

| Field | Order |
|-------|--------|
| **Name** | Body `name` (optional `DEVICE_NAME`) → else tenant **Name prefix** (`meter001`, `meter002`, …; digits grow past 999) → else full `hardwareId` |
| **Profile** | Body `profileId` / `profileName` → else tenant **Default profile** → else platform **Default** |

Set **Name prefix** and **Default profile** once under **Devices → Provisioning key**. Leave `DEVICE_NAME` / `PROFILE_NAME` empty in shared firmware so every board stays identical.

## Operator steps

1. In the app: **Devices → Provisioning key → Generate**. Copy the secret once (shown only then).
2. Set **Default profile** and **Name prefix** (e.g. `meter`) if you want sequential names.
3. Unlock **Allow auto-provision** if it was locked.
4. Flash this sketch (with your `PROVISION_KEY` and `PROVISION_SECRET` at the top of `Provision_https.ino`) on every unit.
5. Power on with Wi‑Fi. Serial shows `[PROV] success` (never prints the token or secret).
6. Confirm the new device on **Devices** (name/profile as above).
7. Copy the token from NVS into an MQTT example (`BasicTelemetry_mqtt`, etc.), or read it in a follow-on sketch from Preferences namespace `ac_prov`, key `deviceToken`.
8. When the plant is commissioned, **Lock** auto-provision so no more boards can join with that key.

## Arduino / PlatformIO

1. Install **AutoconnectoSDK** (brings `AutoconnectoIsrgRoots.h` for Let’s Encrypt).
2. Open `Provision_https.ino`.
3. Set `WIFI_SSID`, `WIFI_PASSWORD`, `PROVISION_KEY`, and `PROVISION_SECRET` at the top of the sketch.
4. Leave optional fields empty for fleet flash (`HARDWARE_ID`, `DEVICE_NAME`, `PROFILE_NAME`).
5. Upload `Provision_https.ino` to ESP32.

## Credential fields (top of `Provision_https.ino`)

| Macro | Required | Purpose |
|-------|----------|---------|
| `WIFI_SSID` / `WIFI_PASSWORD` | Yes | Station Wi‑Fi |
| `PROVISION_KEY` / `PROVISION_SECRET` | Yes | Same values on every board for this tenant |
| `PROVISION_API_BASE` | No | Default `https://api.autoconnecto.in`. Local/E2E may use your API base |
| `HARDWARE_ID` | No | Override; empty = `esp32-` + chip MAC |
| `DEVICE_NAME` | No | Overrides tenant name prefix for this board only — do not set in shared fleet firmware |
| `DEVICE_TYPE` | No | Default `default` |
| `PROFILE_NAME` | No | Overrides tenant default profile; must exist in the tenant |

## HTTP contract

```http
POST {PROVISION_API_BASE}/api/v1/devices/provision
Content-Type: application/json

{
  "provisionKey": "apk_…",
  "provisionSecret": "aps_…",
  "hardwareId": "esp32-aabbccddeeff",
  "name": "optional",
  "deviceType": "optional",
  "profileName": "optional",
  "profileId": "optional"
}
```

Success (any 2xx, typically **201**):

```json
{
  "status": "provisioned",
  "deviceId": "device-…",
  "deviceToken": "…",
  "name": "meter001",
  "hardwareId": "esp32-…"
}
```

Same `hardwareId` again → `status: "already_provisioned"` with the same `deviceId` / token (idempotent; does not burn another plan seat).

Common failures: **401** bad key/secret, **403** locked or plan/license full, **400** bad `hardwareId` or unknown `profileName`.

Never log `provisionSecret` or `deviceToken`.

## NVS layout

Namespace `ac_prov`:

- `deviceToken` — use as MQTT/HTTP username for telemetry sketches
- `hardwareId` — the id that was registered

Later boots skip HTTP if a token is already stored.

## After provision

Use the stored token with:

- `examples/BasicTelemetry_mqtt`
- `examples/Attributes_RestoreOnBoot_mqtt`
- `examples/SwitchControl_mqtt`

Customer guide: **Devices → Provisioning key** in the Autoconnecto docs.

## Local / E2E API

```cpp
#define PROVISION_API_BASE "https://your-api-host"
```

Production default remains `https://api.autoconnecto.in`.
