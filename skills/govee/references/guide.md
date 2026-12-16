# Govee cloud API

Use [openapi.json](openapi.json) for the five HTTP operations, request schemas and per-operation limits. Govee publishes a [page index](https://developer.govee.com/llms.txt) and a Markdown version of each page at its URL plus `.md`.

## Environment

Run [scripts/govee](../scripts/govee) from the skill directory. The helper uses Bash, jq and [curl 8.3+](https://curl.se/docs/manpage.html#--variable). Lamp commands also use Python 3.8+ with the standard library on macOS or Linux. The optional `nix develop` shell includes the tools on Apple Silicon macOS, x86-64 Linux and ARM64 Linux. When copying the skill, include both scripts, preserve the executable bit on `scripts/govee` and exclude `.direnv/`.

| Variable | When used |
| --- | --- |
| `GOVEE_API_KEY` | Required for live calls. The caller supplies it in the process environment. Curl imports the value internally. |
| `GOVEE_LAMP_ID` | Optional default for `scripts/govee lamp` without a selector. Copy the entire `id` from `scripts/govee lamps`, including the slash between SKU and device ID. |

Run `scripts/govee lamps` with just the key to discover lights. Run `scripts/govee devices` to see all device types. A stale default never overrides explicit lookups or limits discovery.

## Lamp index

Both `lamps` and `lamp` merge live lights into `$XDG_STATE_HOME/govee/lamps.json`, defaulting to `~/.local/state/govee/lamps.json`. The file is private to the local user. Use separate state directories for independent households. The skill can be shared without copying this file.

The index maps `SKU/DEVICE` to the latest display name, a confirmed room and named settings. New lamps start with `room: null` and empty settings. A rename keeps preferences. A replacement device receives its own entry even when the display name is unchanged. Missing lights retain their preferences locally and stay out of live results. Always resolve the target again before sending controls.

```json
{
  "version": 1,
  "lamps": {
    "H0000/00:00:00:00:00:00:00:01": {
      "deviceName": "Desk lamp",
      "room": "Study",
      "settings": {
        "reading": {"brightness": 70, "colorTemperatureK": 4000}
      }
    }
  }
}
```

For example, after the user confirms the room and the reading preset for this lamp, use its live ID. `remember` updates only the supplied room or named preset. It works offline, requires a previously discovered ID and never sends a control. Saving the same preset name replaces that preset's entire settings object.

```bash
set -euo pipefail
scripts/govee lamps
lamp=$(scripts/govee lamp --name 'Desk lamp')
id=$(jq -er '.id' <<<"$lamp")
scripts/govee remember "$id" --room Study --preset reading '{"brightness":70,"colorTemperatureK":4000}'
```

Resolve by exact ID or display name, or by case-insensitive room. A single-lamp lookup fails if several lights match. For a room-wide request, list all current matches with `scripts/govee lamps | jq --arg room "$room" '.[] | select(.room == $room)'` using the saved spelling. For each intended light, use `lamp --id` and check that lamp's capabilities and settings individually.

```bash
set -euo pipefail
lamp=$(scripts/govee lamp --room Study)
sku=$(jq -er '.sku' <<<"$lamp")
device=$(jq -er '.device' <<<"$lamp")
jq -e '.settings.reading' <<<"$lamp"
scripts/govee state "$sku" "$device"
```

For a saved white-light preset, match `colorTemperatureK` with `devices.capabilities.color_setting` and `brightness` with `devices.capabilities.range` when discovery advertises them. Send each value separately. Keep the stored preferences unchanged when adjusting the lamp temporarily.

## Connect a new account

1. Reuse the account's current API key. Since 15 May 2026, generating a new key immediately disables all earlier keys for that account. Coordinate any replacement across integrations. See [Govee's key policy](https://developer.govee.com/changelog/important-policy-update-important-notice-regarding-api-key-security-management).
2. If the user needs their first key, open **Govee Home → My Profile → Settings → Apply for API Key**. Submit a name and reason. Govee emails the key to the account address. See [getting started](https://developer.govee.com/docs/getting-started) and [application screenshots](https://developer.govee.com/reference/apply-you-govee-api-key).
3. Supply `GOVEE_API_KEY` through the calling environment. Keep credentials out of source control, output and logs.

## Choose a device and command

Use [discovery](https://developer.govee.com/reference/get-you-devices) to match the user's device by name and identify it by **both** `sku` and `device`. Several devices can share a name or SKU. Resolve ambiguous targets before changing anything. The [model list](supported-models.md) is a compatibility reference. The account's `data[].capabilities` determines what each device supports.

To inspect a lamp's controls, run `scripts/govee lamp --id "$id" | jq '.capabilities[]'`. For other devices, run `scripts/govee devices | jq --arg id "$device" --arg sku "$sku" '.data[] | select(.device == $id and .sku == $sku) | .capabilities[]'`.

For every POST, generate a unique string `requestId`. Put `sku` and `device` in `payload`. For [control](https://developer.govee.com/reference/control-you-devices), add one `payload.capability` with the returned `type`, `instance` and a JSON `value`. Build it from that instance's `parameters`.

| Parameter | How to choose the value |
| --- | --- |
| `ENUM` | Match `options[].name` and copy its `value` with the original JSON type. Power and toggles use numeric `1` and `0`. |
| `INTEGER` | Follow `range.min`, `max`, `precision` and `unit`. For `colorRgb`, convert the six hexadecimal digits to a decimal integer. Blue `#0000FF` becomes `255`. |
| `STRUCT` | Use each `fields[].fieldName` as a key and honor its `required` flag. For `workMode`, match the chosen mode's name in the `modeValue` field to find its options or default. For appliance temperatures specify the advertised unit explicitly. |
| `Array` | Use the allowed `options` or the field's `elementRange` and `size`. For example, a segmented color value can be `{"segment":[0,2],"rgb":255}`. |

Use the device's metadata when examples disagree. Govee's control examples include misspellings of `targetTemperature` and `sliderTemperature` and a zero Kelvin value outside the example lamp's range.

## Select a scene

Look for static scenes and snapshots in discovery. For more effects, query [dynamic or DIY scenes](https://developer.govee.com/reference/get-light-scene) for the same device. Match the requested name in `payload.capabilities[].parameters.options`. Copy the enclosing type and instance along with the **entire option value**. A static scene or DIY value may be an integer. A dynamic light scene uses a pair of IDs.

An empty static list can coexist with many dynamic scenes. A DIY lookup with no choices can omit `parameters` altogether. Use `.payload.capabilities[] | .parameters.options[]?` in jq to skip missing choices.

For example, if that device returned these IDs, send this object as `payload.capability`.

```json
{"type":"devices.capabilities.dynamic_scene","instance":"lightScene","value":{"paramId":4280,"id":3853}}
```

## Interpret the result

Check the HTTP status and any response `code`. On 400, recheck the shape and limits. On 401, check the configured key. On 404, rediscover the device and instance. On 429, back off and respect both device and account limits.

On a control response, look for `capability` at the top level. When present, compare its `type`, `instance` and `value` with the request and check `capability.state.status` for `success`. This acknowledges the command. A separate query can confirm the resulting settings only for readable instances.

To verify a change, use [device state](https://developer.govee.com/reference/get-devices-status) and match `payload.capabilities[]` by type and instance. Check `online` first. If its `state.value` is `false`, the readings are historical. An empty string means the value cannot be queried. Preserve real zero and false values. Read sensors through `devices.capabilities.property`. Use [MQTT](events.md) for event-only capabilities.

## Empty inventory

A successful discovery response can contain `data: []`. Check that the calling process received the current `GOVEE_API_KEY` without displaying its value. Retry discovery once. If still empty, check the Govee Home account that issued the key, the model and the device's Wi-Fi connection. The [older Govee API](https://govee-public.s3.amazonaws.com/developer-docs/GoveeAPIReference.pdf) can also return success with no devices. Never guess an identifier or use one from an example.

[Govee LAN discovery](https://app-h5.govee.com/user-manual/wlan-guide) requires a compatible model with LAN Control enabled on the same local network. Its response identifies a model and device ID but does not establish a room. No reply is inconclusive. Ask for the device name, model or account confirmation when needed, keeping the API key private.
