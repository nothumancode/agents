# Govee MCP tools

The tools use the Govee cloud account connected to the server. The Worker supplies the key and a unique request ID. Pass tool arguments as objects, not strings or HTTP payload wrappers. See [openapi.json](openapi.json) for the five underlying HTTP operations and their limits.

## Lamp index

Call `lamps` with `{}` for current lights. Use `devices` for all device types and advertised capabilities. The shared index preserves rooms and settings across renames and temporary absences. A replacement device gets a new entry, even if the name is unchanged. New lights have a null room and no settings.

For a single lamp, call `lamp` with `{"name":"Desk lamp"}`, `{"room":"Study"}` or the full `id` from `lamps`. A stale default never overrides an explicit selector. An ambiguous room needs clarification unless the user requested all its lamps.

After the user confirms the room and preset, call `remember` with the real ID in place of the example:

```json
{
  "id": "H0000/00:00:00:00:00:00:00:01",
  "room": "Study",
  "preset": {
    "name": "reading",
    "settings": {"brightness": 70, "colorTemperatureK": 4000}
  }
}
```

Only supplied preferences change. A preset replaces the entire preset of the same name. Use `"default":true` to choose this lamp as the household default or `"default":false` to clear it. This works with a previously discovered ID even when offline. It sends no control.

To apply a saved preset, resolve the live lamp again. Read `settings.reading`, compare it with the current capabilities and check `state` with the returned `sku` and `device`. Call `control` once per capability. For example, if advertised:

```json
{
  "sku": "H0000",
  "device": "00:00:00:00:00:00:00:01",
  "capability": {"type":"devices.capabilities.range","instance":"brightness","value":70}
}
```

## Choose a device and command

Use both `sku` and `device` from discovery. Several devices can share a name or SKU. The [model list](supported-models.md) is a compatibility reference. Each device's live `capabilities` determines what it supports.

Copy the advertised type and instance. Determine the JSON value from that instance's parameters:

| Parameter | Value |
| --- | --- |
| ENUM | Match the option name and preserve its value's JSON type. Power and toggles use numeric 1 and 0. |
| INTEGER | Follow range, precision and unit. For colorRgb, convert six hex digits to a decimal integer. Blue #0000FF becomes 255. |
| STRUCT | Use each fieldName as a key and honor required fields. For workMode, match the chosen mode's name in modeValue. Specify the advertised unit for appliance temperatures. |
| Array | Check options or elementRange and size. A segmented colour value can be `{"segment":[0,2],"rgb":255}`. |

## Select a scene

Look for static scenes and snapshots in discovery. Call `scenes` with the same `sku` and `device` and either `"kind":"dynamic"` or `"kind":"diy"`. Match the name in `payload.capabilities[].parameters.options`. Copy the enclosing type and instance and the **entire option value**. A static or DIY option can be an integer. A dynamic option can contain two IDs:

```json
{"type":"devices.capabilities.dynamic_scene","instance":"lightScene","value":{"paramId":4280,"id":3853}}
```

Use only IDs returned for that device. An empty static list does not rule out dynamic scenes. A DIY response without choices can omit parameters.

## Interpret the result

On 400 check the arguments and limits. On 401 ask the operator to check the Worker secret privately. On 404 rediscover the device and instance. On 429 back off and respect device and account limits. Do not generate a replacement key as a troubleshooting step: [Govee invalidates earlier keys](https://developer.govee.com/changelog/important-policy-update-important-notice-regarding-api-key-security-management).

A successful control acknowledges the request. To verify a change, call `state` and match `payload.capabilities[]` by type and instance. If the online state is false, readings are historical. An empty string means the value cannot be queried. Preserve real zero and false values. Read sensors through `devices.capabilities.property`. Event-only data is unavailable.

## Empty inventory

Discovery can succeed with `data: []`. Retry once. If still empty, check the Govee Home account that issued the key, the model and Wi-Fi connectivity. Do not guess an ID or reuse an example.
