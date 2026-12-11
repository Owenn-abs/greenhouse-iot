# Architecture and decisions

## Choosing the Gateway

I evaluated ThingsBoard IoT Gateway as an alternative to maintaining the custom Python MQTT bridge. After the ARM64 Docker smoke test, ThingsBoard 3.8.5 started with the legacy bridge stopped. CoreIOT showed the Gateway online, and the Gateway applied connector changes through Remote Configuration. [Docker smoke test](gateway-evidence.md#docker-on-raspberry-pi) · [Gateway startup](gateway-evidence.md#gateway-startup-and-coreiot-connection) · [Connector reload](gateway-evidence.md#mosquitto-connector-and-remote-configuration)

Mosquitto runs on the Pi host so the nodes can publish over the LAN during a cloud outage. Docker's `host.docker.internal:host-gateway` mapping lets the connector reach the host broker from the bridge network. After the remote update, Mosquitto logged the authenticated connection and the Gateway logged its Node B subscription. [Broker and connector logs](gateway-evidence.md#mosquitto-connector-and-remote-configuration)

The built-in JSON converter mapped physical Node B's DHT20 and raw ADC readings. Simulated Node A telemetry exercised the second device mapping, and commands from the CoreIOT RPC debug terminal tested the downlink. The first RPC attempt reached the broker with `params` as an escaped JSON string, so I switched to an unquoted expression to pass a JSON object. Commands are non-retained to prevent replay on reconnect. The broker output verifies forwarding. Physical Node A execution and feedback remain open. [Node B uplink](gateway-evidence.md#telemetry-from-physical-node-b) · [Simulated Node A uplink](gateway-evidence.md#simulated-node-a-telemetry) · [RPC payloads](gateway-evidence.md#rpc-forwarding-to-node-a)

With cloud MQTT blocked, Node B kept publishing locally. At reconnect, SQLite held 16 records. The next statistics interval reported 22 pushed records, consistent with the backlog plus new readings, and the CoreIOT chart showed readings from the outage. After the four PoC checks, I chose ThingsBoard as the primary Gateway because it already provided the connector, device management, RPC forwarding, and SQLite queue. The Python bridge remains an inactive fallback. [Outage and backfill evidence](gateway-evidence.md#sqlite-buffering-and-historical-backfill)

## Changes after the PoC

The SQLite database and its write-ahead log (WAL) files were in the container's `/data` directory. I moved the entire directory to a named volume so it would survive container recreation. The Gateway restored its mappings and connections on startup. The queue was empty during migration, so recreation with pending records remains unverified. Private backups preserve the active configuration, and sanitized examples are available in the repository. [Volume migration](gateway-evidence.md#sqlite-volume-migration) · [Backups and templates](gateway-evidence.md#configuration-backups-and-templates)

A physical Node B power cycle produced `Offline` and `Online` on the same MQTT topic. Because the installed connector checked connect requests first, I added an adapter that splits those events into two topics. The adapter runs under systemd and connects only to Mosquitto. CoreIOT tracks connection events separately from inactivity, so the device initially still showed Active after a recorded disconnect. [Node B power cycle](gateway-evidence.md#physical-node-b-power-cycle) · [Adapter and CoreIOT timestamps](gateway-evidence.md#lwt-adapter-and-coreiot-device-state) · [Service startup](gateway-evidence.md#lwt-adapter-service-startup)

The `tele_period_s` mapping sends Tasmota's `TelePeriod` command to Node B. The MQTT capture records both the acknowledgement and the change in publish interval. The Gateway's built-in Statistics Service reports Pi uptime, CPU temperature, and connected-device count over the existing CoreIOT connection. [Telemetry period measurements](gateway-evidence.md#node-b-telemetry-period) · [Health statistics samples](gateway-evidence.md#gateway-health-statistics)

## Message paths

```mermaid
flowchart LR
    A["Node A integration<br/>Simulated endpoint in the PoC"]
    B["Node B<br/>ESP32 / Tasmota"]
    subgraph Pi["Raspberry Pi 4"]
        M["Mosquitto<br/>systemd service"]
        G["ThingsBoard IoT Gateway 3.8.5<br/>Docker / gh-mqtt"]
        S[("SQLite queue<br/>tb-gw-data")]
        L["LWT status adapter<br/>systemd service"]
        W["Production Local Web UI<br/>Planned"]
        M <-->|"MQTT connector"| G
        M -->|"Original node status"| L
        L -->|"Separate online/offline events"| M
        G <-->|"Queue and drain"| S
        W -.-> M
    end
    A <-->|"Simulated telemetry and RPC transport"| M
    B <-->|"Sensor data, status, TelePeriod"| M
    G <-->|"Gateway MQTT API"| C["CoreIOT<br/>gh-gateway"]
```

The diagram shows the simulated Node A path used in the PoC. The physical controller will own pump and fan outputs, command validation, mode, local interlocks, and actual state feedback. Future automation must exclude stale or backfilled data from actuation. The Local Web UI remains planned. [Open integration work](gateway-evidence.md#what-i-still-need-to-verify)
