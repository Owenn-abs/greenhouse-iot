# Greenhouse IoT

Two ESP32 nodes monitor a greenhouse. CoreIOT uses Zone 1 soil moisture to control irrigation and indoor temperature to control ventilation. A Raspberry Pi connects the nodes to the cloud and hosts a local dashboard that keeps working when the internet goes down.

> **Before connecting the pump and fan**, check [Node A's configuration](firmware/node-a/include/config.h). The default build simulates Zone 1 moisture for demonstrations. Both outputs still drive real hardware. Disconnect the loads for a dry run.

## How it works



- **Node A** reads the Zone 1 soil probe, tank level, outdoor temperature and humidity (SHT40), and light (BH1750). It boots in Manual with both outputs off. It blocks or stops pumping when the water reading is low, invalid, or stale, and enforces a local runtime limit.
- **Node B** reads indoor temperature and humidity (DHT20) and the Zone 2 soil probe. Zone 2 moisture is an estimate based on the same calibration points as Zone 1. It does not trigger irrigation.
- **Raspberry Pi** runs Mosquitto and a device status adapter as system services. ThingsBoard IoT Gateway runs in Docker, buffers telemetry in SQLite during cloud outages, and forwards it after reconnection.
- **CoreIOT** runs separate automation and alarm rule chains. In Auto, commands for both outputs go to Node A. The dashboard shows the output states reported by the board.

## Where to monitor and control

| Interface | Access | Features |
| --- | --- | --- |
| [Node A web page](firmware/node-a/README.md#local-web-ui) | `http://<node-a-ip>/` | Read sensors and control outputs directly over Wi-Fi, even when the Pi is unavailable. |
| [Pi dashboard](gateway/web/README.md) | `http://<pi-ip>:8080/` | Monitor both nodes, control outputs, schedule runs, review alerts and watering history, export CSV, and check gateway health. |
| [CoreIOT dashboard](coreiot/README.md) | Greenhouse → Overview or Environment | View current readings, compare indoor and outdoor trends, and inspect active alarms. |

Keep both HTTP interfaces on a trusted LAN. The Pi dashboard has separate viewer and operator accounts.

## Setup

Run the commands below from the repository root on the indicated machine.

1. **Raspberry Pi** — Follow the [gateway setup guide](docs/gateway/deployment-and-configuration.md) to configure Mosquitto, Docker, the gateway and device status adapter. Copy [gateway/.env.example](gateway/.env.example) to `gateway/.env` and supply your own credentials. The files in [gateway/thingsboard](gateway/thingsboard/) are configuration examples and adapter code.
2. **Development machine** — Copy [secrets.example.h](firmware/node-a/include/secrets.example.h) to `firmware/node-a/include/secrets.h`. Configure Wi-Fi, MQTT and web access. Review the [Node A guide](firmware/node-a/README.md), then build with PlatformIO.

   ```sh
   pio run -d firmware/node-a -e yolo_uno
   ```

   To flash the connected board, append `-t upload`. Set `GH_DEMO_MODE=0` before building for real soil measurements.

3. **Node B** — Follow the [Tasmota and Berry guide](firmware/node-b/README.md). Check that both nodes publish to the Pi using the [MQTT topic reference](docs/gateway/mqtt-integration.md).
4. **Raspberry Pi** — Run the [web installer](gateway/web/install.sh) as the Pi user and follow the account setup prompts.

   ```sh
   bash gateway/web/install.sh
   ```

5. **CoreIOT** — Follow the [import guide](coreiot/README.md) to connect the two rule chains to Root and import the dashboard. Keep `gh_rpc_enabled=false` while checking telemetry and automation previews.

## First checks

Open the Pi dashboard and verify that both nodes are online, timestamps advance, and Node A reports Manual with the pump and fan off. Compare the readings with CoreIOT. During a demonstration, use `demo_soil_pct` for simulated moisture and keep the physical probe reading visible separately.

Before testing Auto, pause Pi schedules for the same outputs. Both sources send commands marked `source: "rule"`. Check the resulting `pump` and `fan` telemetry after each command. A forwarded RPC alone cannot confirm that Node A changed its outputs.

See the [gateway evidence log](docs/gateway/gateway-evidence.md) for recorded connectivity and offline recovery tests.
