---
name: govee
description: Discover Govee lights and appliances, remember lamp rooms and preferred settings, check live state, and control devices. Use for requests to list lamps, identify a room's lights, recall a preset, or adjust power, brightness, colour temperature or scenes.
---

# Govee

Use the Govee tools on the connected MCP portal. The portal may prefix tool names with the server ID. The server manages the API key. Never ask for the key in chat. Rooms, presets and the default lamp are shared by the household.

## Find and remember lamps

- Call `lamps` to list current lights with their names, rooms, presets and default. Discovery refreshes the index but does not change any lights.
- Call `lamp` with one selector: exact `id`, exact `name`, or case-insensitive `room`. A SKU identifies a model, not a particular lamp. Only omit the selector for an unspecified target: this uses the saved default or the sole live light.
- If zero or multiple lights match, list the candidates and clarify. Never substitute a default for an unknown room. For an explicit whole-room request, resolve each matching live ID separately.
- Discovery does not establish the room. When the user confirms a room, use `remember` with the full `id` and `room`. Save a named preset or change the shared default only when requested. Keep transient adjustments separate. See [examples](references/guide.md#lamp-index).

## Apply a setting

1. Resolve the live lamp. For other devices, use `devices` and match the name and type. Always keep `sku` and `device` together. See [empty inventory](references/guide.md#empty-inventory) if needed.
2. Check the target's capabilities. Call `state` and treat offline readings as historical.
3. For a personal preset such as “my night setting”, read `settings.night` on the resolved lamp. Check each value against the current capabilities. Ask for missing preferences. For built-in or DIY scenes, see [scene selection](references/guide.md#select-a-scene).
4. Call `control` once per change. Use the advertised `type`, `instance` and allowed `value`. For a white-light preset, set `powerSwitch` if needed, then `colorTemperatureK` and `brightness`. Preserve other settings for a single adjustment.
5. Check the acknowledgement and read back queryable state. Changes can take a few seconds. Recheck before retrying an acknowledged or timed-out request. Empty scene state cannot confirm a scene. Report the acknowledgement separately.

Event-only capabilities (MQTT) are not available through this server. See the [guide](references/guide.md), [API schemas and quotas](references/openapi.json) and [supported models](references/supported-models.md).
