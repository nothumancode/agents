# Govee device events over MQTT

Use this when [discovery](https://developer.govee.com/reference/get-you-devices) lists `devices.capabilities.event` for the target device. The [state endpoint](https://developer.govee.com/reference/get-devices-status) cannot retrieve these events. Subscribe before the event occurs.

## Subscribe

- Connect over TLS to `mqtts://mqtt.openapi.govee.com:8883`.
- Supply the current Govee API key as both username and password.
- Subscribe to `GA/<API_KEY>`, replacing the placeholder with the key. Redact the entire topic and credentials in logs.

The [Govee event reference](https://developer.govee.com/reference/subscribe-device-event) specifies the `GA/` prefix in the connection parameters. Its JavaScript sample omits the prefix. This guide follows the parameter list.

## Read notifications

Decode the JSON message, match `sku` and `device`, then inspect each capability's `instance` and **array** of `state` entries. Each entry has a name and value and may include a message. Use the device's `eventState.options` when available.

```json
{
  "sku": "H5127",
  "device": "00:00:00:00:00:00:00:02",
  "deviceName": "Hall",
  "capabilities": [{
    "type": "devices.capabilities.event",
    "instance": "bodyAppearedEvent",
    "state": [{"name": "Presence", "value": 1}]
  }]
}
```

For the H5127, `bodyAppearedEvent` uses `1` for presence and `2` for absence. Other event types have their own meanings. For example, the H7172 uses `lackWaterEvent` with value `1` for low water.
