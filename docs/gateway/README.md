# Greenhouse IoT Gateway

ThingsBoard IoT Gateway 3.8.5 is the primary Gateway. It runs in Docker on the Raspberry Pi and connects the Pi's Mosquitto broker to CoreIOT. The choice followed a proof of concept (PoC) that verified the MQTT routes and recovered historical Node B data after a cloud outage. [Architecture decision](architecture-and-decisions.md#choosing-the-gateway)

The PoC used readings from a physical Node B and simulated telemetry for Node A. Node A commands were observed on the broker. Physical actuator operation and full system acceptance remain open. [Gateway implementation evidence](gateway-evidence.md) · [Acceptance status](gateway-evidence.md#what-i-still-need-to-verify)

| Document | What it covers |
| --- | --- |
| [Architecture and decisions](architecture-and-decisions.md) | Component boundaries, message paths, and why ThingsBoard replaced the custom bridge as the primary Gateway |
| [Deployment and configuration](deployment-and-configuration.md) | Pi setup, persistent volumes, service operation, backups, and differences between the templates and the tested Pi |
| [MQTT integration](mqtt-integration.md) | Telemetry, RPC, device status, Shared Attributes, and health metrics |
| [Implementation evidence](gateway-evidence.md) | Original log excerpts, payloads, screenshot transcriptions, and the limits of each check |

For Node B wiring and the sensor driver, see the [Node B firmware guide](../../firmware/node-b/README.md) and [DHT20 implementation notes](../node-b/solution_implemented.md).
