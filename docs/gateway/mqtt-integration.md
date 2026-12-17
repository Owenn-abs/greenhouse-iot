# MQTT integration

The `gh-mqtt` connector connects to Mosquitto over MQTT 3.1.1 and maps telemetry to the CoreIOT devices `gh-node-a` and `gh-node-b` under the `greenhouse-node` profile. Both telemetry converters use `useReceivedTs: true`. See [Configuration snapshots and runtime differences](deployment-and-configuration.md#configuration-snapshots-and-runtime-differences).

## Telemetry uplink

Node B publishes Tasmota JSON from the physical ESP32 to `tele/gh-node-b/SENSOR`. The connector subscribes with QoS 1 and uses its built-in JSON converter.

| Tasmota field | CoreIOT key | Type and unit |
| --- | --- | --- |
| `DHT20.Temperature` | `temperature` | Double, °C in the tested setup |
| `DHT20.Humidity` | `humidity` | Double, % relative humidity |
| `ANALOG.A1` | `soil_raw` | Integer, raw ADC counts |

Keep `soil_raw` out of irrigation decisions until soil calibration and validity checks have been verified. [Physical Node B payloads and CoreIOT readings](gateway-evidence.md#telemetry-from-physical-node-b)

Node A publishes 19 mapped fields on `gh/node-a/telemetry` covering output state, sequence, water, light, outdoor climate, Modbus errors and soil. Keep `demo_soil_pct` separate from physical `soil_moisture`. The connector maps `ip` from `gh/node-a/info` as a client attribute. [Simulated payload and CoreIOT values](gateway-evidence.md#simulated-node-a-telemetry) · [Checked-in connector mapping](../../gateway/thingsboard/ghMqtt.example.json)

## RPC downlink

The connector accepts one-way server-side RPC for device filter `^gh-node-a$` and method filters `^setPump$`, `^setFan$`, and `^setMode$`. All three routes publish to `gh/node-a/cmd`. Each template inserts the original RPC parameters through an unquoted `${params}` expression, so `params` remains a JSON object and fields such as `source: "rule"` pass through.

```json
{"method":"setPump","params":{"on":true,"duration_s":10,"source":"rule"}}
```

The broker capture shows QoS 0 and retain false, the connector defaults in 3.8.5 when the mapping omits those fields. Non-retained commands prevent Mosquitto from replaying an old command when a node subscribes or reconnects. The capture verifies forwarding of the one-way RPC. Verifying motor operation requires feedback from physical Node A. [RPC broker logs and replay-check limitation](gateway-evidence.md#rpc-forwarding-to-node-a) · [ThingsBoard 3.8.5 RPC publishing code](https://github.com/thingsboard/thingsboard-gateway/blob/3.8.5/thingsboard_gateway/connectors/mqtt/mqtt_connector.py#L889-L896)

## LWT and connection status

In ThingsBoard IoT Gateway 3.8.5, the MQTT connector checks Connect mappings before Disconnect mappings. If a Connect mapping matches the topic, the connector skips Disconnect processing for that message. With a shared topic filter, an offline payload can therefore reach the Connect handler. [Installed connector excerpt](gateway-evidence.md#lwt-adapter-and-coreiot-device-state) · [ThingsBoard 3.8.5 message dispatch](https://github.com/thingsboard/thingsboard-gateway/blob/3.8.5/thingsboard_gateway/connectors/mqtt/mqtt_connector.py#L589-L642)

The host-side adapter subscribes to the original topics with QoS 1 on each broker connection. It trims and lowercases the payload, accepts `online` or `offline`, and ignores other values. It publishes a JSON object such as `{"deviceName":"gh-node-b"}` with QoS 1 and retain false.

| Original topic | Node status payloads | Derived event topics |
| --- | --- | --- |
| `gh/node-a/status` | `online` / `offline` | `gh/gateway/status/gh-node-a/online` and `gh/gateway/status/gh-node-a/offline` |
| `tele/gh-node-b/LWT` | `Online` / `Offline` | `gh/gateway/status/gh-node-b/online` and `gh/gateway/status/gh-node-b/offline` |

The tested Node B Connect mapping matches `gh/gateway/status/gh-node-b/online`, and the Disconnect mapping matches `gh/gateway/status/gh-node-b/offline`. Both use the constant device name `gh-node-b` from their configuration. The adapter also includes a `deviceName` field in its JSON payload. The connector also maps both derived Node A events to `gh-node-a`. The adapter uses only Mosquitto credentials. The Gateway owns the CoreIOT session and handles telemetry, downlinks, and buffering. [Node B connector logs](gateway-evidence.md#lwt-adapter-and-coreiot-device-state) · [LWT adapter source](../../gateway/thingsboard/lwt_adapter.py)

CoreIOT server attributes recorded the physical Node B disconnect and reconnect. The test set the platform's per-device `inactivityTimeout` to `30000` ms. The Gateway's inactivity check is configured separately in `tb_gateway.json`. Automatic resynchronization after a Gateway-only restart remains unverified. The adapter's derived events are non-retained, so the Gateway needs a fresh event or another source of state on reconnect. [Physical power-cycle log](gateway-evidence.md#physical-node-b-power-cycle) · [CoreIOT event timestamps](gateway-evidence.md#cloud-state-behavior) · [Service startup and resynchronization limit](gateway-evidence.md#lwt-adapter-service-startup)

## Node A Shared Attributes

The connector forwards `tele_period_s`, `soil_min`, `soil_max` and `temp_max` individually to `gh/node-a/attributes` as retained JSON. Only the last update on this topic is retained. Node A merges updates with its saved settings.

## Node B Shared Attributes

The tested runtime configuration forwards CoreIOT's `tele_period_s` Shared Attribute to Tasmota through `gh-mqtt`.

| Setting | Value |
| --- | --- |
| Device filter | `^gh-node-b$` |
| Attribute filter | `^tele_period_s$` |
| MQTT topic | `cmnd/gh-node-b/TelePeriod` |
| MQTT payload | The attribute value (`${attributeValue}`), for example `15` |
| Retain | `false` |

The first mapping had Topic and Value expressions reversed. After correcting them, Tasmota acknowledged `12`, clamped `5` to `10`, then acknowledged `15`. The next two sensor intervals measured 15 seconds each. For periodic telemetry, Tasmota accepts 10–3600 seconds. Values `0` and `1` have special meanings in Tasmota, so use an integer in the supported interval for this setting. Keep the CoreIOT inactivity timeout above the configured publish interval with room for network or processing delays. The 30-second timeout was a test setting. [Commands, acknowledgements, and receipt times](gateway-evidence.md#node-b-telemetry-period) · [Tasmota TelePeriod command reference](https://tasmota.github.io/docs/Commands/#teleperiod)

## Gateway health monitoring

The Gateway uses built-in General Statistics for counters such as the storage queue size, records pulled from storage, and records pushed to CoreIOT. Custom Statistics runs the configured commands inside the Gateway container, so health reporting shares the existing CoreIOT connection and requires no additional Python service.

| Custom metric | Source |
| --- | --- |
| `uptime` | System uptime from `/proc/uptime` |
| `cpu_temp` | Reading from the Raspberry Pi's Linux thermal interface, converted to degrees Celsius |
| `connected_devices` | Number of entries explicitly marked `disconnected: false` in `connected_devices.json` |

During the Pi test, `gh-gateway` reported all three custom metrics as telemetry every 60 seconds. The captured samples show the device count falling from `1` to `0` on disconnect. The later return to `1` was observed after reconnect, outside the captured samples. The Gateway already reports `Version` as a native client attribute. Publishing a lowercase `version` and copying the custom metrics to client attributes through a Rule Engine branch remain proposals. [Commands, samples, and reconnect confirmation](gateway-evidence.md#gateway-health-statistics) · [ThingsBoard General and Custom Statistics](https://thingsboard.io/docs/iot-gateway/config/general/)
