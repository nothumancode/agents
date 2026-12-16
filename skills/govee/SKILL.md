---
name: govee
description: Discover Govee lights and appliances, remember lamp rooms and preferred settings, check live state, and control devices through the Govee cloud API. Use for requests to list lamps, identify a room's lights, recall a preset, or adjust power, brightness, colour temperature or scenes.
---

# Govee

Run [scripts/govee](scripts/govee) from this skill directory. The caller supplies `GOVEE_API_KEY` for live requests. `GOVEE_LAMP_ID` is optional and identifies a default light by `SKU/DEVICE`. Leave credential management to the user. Never print the key, pass it in arguments, store it in the index or enable HTTP tracing. See [setup](references/guide.md#environment) for requirements.

## Find and remember lamps

- For “which lamps do I have?”, run `scripts/govee lamps`. Report the live names and known rooms. This refreshes the [local JSON index](references/guide.md#lamp-index) even without a default lamp. It does not change any lights.
- For a particular light, run `scripts/govee lamp --room "$room"`, `--name "$name"` or `--id "$id"`. Each lookup joins live capabilities with the saved room and settings. An explicit selector takes precedence over the default.
- Use `scripts/govee lamp` with no selector only for an unspecified target. It uses the optional default or the sole live light. If there are zero or multiple matches, list the candidates and clarify before controlling anything. Never substitute the default for an unknown room. A SKU alone identifies a model.
- Govee discovery does not establish the room. When the user identifies a lamp, save it with `scripts/govee remember "$id" --room "$room"`. Learn rooms incrementally. If several lamps share a room, resolve each ID individually when the user requests the whole room.
- Save preferences the user chooses with `scripts/govee remember "$id" --preset "$label" "$settings_json"`. Use the exact `id` from discovery. Keep transient adjustments separate from saved presets. Personal details belong only in the local index.

## Apply a setting

1. Resolve the live target. For appliances and other devices, run `scripts/govee devices` and match name and type. Keep `sku` and `device` together. See [empty inventory](references/guide.md#empty-inventory) if necessary.
2. Inspect the target's capabilities and run `scripts/govee state "$sku" "$device"`. Treat readings as historical if offline.
3. For a personal preset such as “my night setting”, read the resolved lamp's `settings.night`. Check each saved value against the current capabilities. If no preset is saved, clarify the desired values. For a requested built-in or DIY scene, consult [scene selection](references/guide.md#select-a-scene).
4. Send one change at a time using `scripts/govee control "$sku" "$device" "$capability"`. Build each JSON object from the returned `type`, `instance` and allowed `value`. When turning on a lamp with a white-light preset, set `powerSwitch` if needed, then `colorTemperatureK` and `brightness`. Preserve other settings for a single adjustment.
5. Check the acknowledgement and read back queryable state. A recent change can take a few seconds to appear. Recheck before retrying an acknowledged or timed-out request. An empty `lightScene` state cannot confirm a scene. Report the acknowledgement separately.

Use [the guide](references/guide.md) for command examples, [OpenAPI](references/openapi.json) for HTTP details and quotas, [models](references/supported-models.md) for compatibility and [events](references/events.md) for MQTT. When an action teaches a reusable behavior, update this skill or its references. Keep secrets, household identifiers and raw account responses out of the shared files.
