# Gateway implementation evidence

This record covers the Gateway setup on 11 December 2026 on a Raspberry Pi 4 running Raspberry Pi OS Lite (Debian 13 Trixie, ARM64). The terminal blocks come from separate sessions. The tables identify selected counters and transcribed screenshot values.

Docker and Gateway logs use UTC. Pi subscriber and CoreIOT display times use UTC+07:00, and Tasmota payloads retain the original device timestamps. Screenshot filenames refer to the source record. The documentation includes the supplied transcriptions and references.

The four Gateway proof-of-concept (PoC) checks passed in the test setup, which used physical Node B sensor data, simulated Node A telemetry, and broker-side observation of RPC commands. Physical Node A integration and full system acceptance remain open.

See [Architecture and decisions](architecture-and-decisions.md) for the decisions supported by this record.

## Docker on Raspberry Pi

To check ARM64 compatibility before choosing between ThingsBoard and the custom Python bridge, I installed Docker Engine and Docker Compose from the Debian Trixie ARM64 repository, ran the hello-world container, and pulled the ThingsBoard Gateway image.

Terminal output excerpt:

```text
owen@owennn-gateway:~ $ sudo systemctl is-active docker
active
owen@owennn-gateway:~ $ docker --version
Docker version 29.10.2, build 57d3ebd
owen@owennn-gateway:~ $ docker compose version
Docker Compose version v5.8.1
owen@owennn-gateway:~ $ sudo docker run --rm hello-world
...
Hello from Docker!
This message shows that your installation appears to be working correctly.
...
The Docker daemon pulled the "hello-world" image from the Docker Hub.
(arm64v8)
```

Image pull excerpt:

```text
owen@owennn-gateway:~ $ sudo docker pull --platform linux/arm64 thingsboard/tb-gateway:3.8-stable
3.8-stable: Pulling from thingsboard/tb-gateway
...
Digest: sha256:7d3d5bac3b75f5c78f29b97732e9ec2760ccaf2fad68ba81fb7d6261f48435c2
Status: Downloaded newer image for thingsboard/tb-gateway:3.8-stable
docker.io/thingsboard/tb-gateway:3.8-stable
```

Mosquitto and legacy bridge service checks before Gateway startup

```text
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ systemctl is-active mosquitto
active
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ systemctl is-active gh-bridge
inactive
```

Compose initially warned about the obsolete top-level `version` attribute. After removing it, `sudo docker compose --env-file ../.env config -q` returned no output.

## Gateway startup and CoreIOT connection

The ThingsBoard IoT Gateway container started through Docker Compose and connected to the CoreIOT Gateway entity `gh-gateway` to test cloud management and Remote Configuration.

Container output excerpt:

```text
NAME         IMAGE                               COMMAND                  SERVICE      CREATED         STATUS         PORTS
tb-gateway   thingsboard/tb-gateway:3.8-stable   "/bin/sh /start-gate…"   tb-gateway   5 seconds ago   Up 4 seconds   0.0.0.0:5000->5000/tcp, [::]:5000->5000/tcp

2026-12-11 12:00:45.678 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - __init__ - 155 - Gateway starting...
2026-12-11 12:00:45.687 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - __init__ - 169 - ThingsBoard IoT gateway version: 3.8.5
2026-12-11 12:00:45.688 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - _load_connectors - 981 - Connectors - not found, waiting for remote configuration.
2026-12-11 12:00:50.241 - |INFO| - [tb_client.py] - tb_client - _on_connect - 381 - MQTT client connected to platform app.coreiot.io: 1883
2026-12-11 12:00:51.120 - |INFO| - [tb_gateway_remote_configurator.py] - tb_gateway_remote_configurator - __init__ - 85 - Remote Configurator started
2026-12-11 12:00:51.127 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - __init__ - 287 - Gateway started.
```

Before the MQTT connector was added, CoreIOT Gateway Management showed `gh-gateway` as Active on version 3.8.5, with zero devices, connectors, or errors.

## Mosquitto connector and remote configuration

The `gh-mqtt` connector used Docker's host-gateway mapping to reach Mosquitto from the container's bridge network.

Configuration observed:

| Field | Value |
| --- | --- |
| Host | `host.docker.internal` |
| Port | 1883 |
| Protocol | MQTT 3.1.1 (UI label 3.11) |
| Client ID | `gh-tb-connector` |
| Security | Basic authentication |
| Username | `gh` |
| Network | Docker bridge with `host.docker.internal:host-gateway` |

Broker log excerpt:

```text
1796990705: New connection from 172.18.0.2:48891 on port 1883.
1796990705: New client connected from 172.18.0.2:48891 as gh-tb-connector (p2, c1, k60, u'gh').
```

Gateway log excerpt:

```text
2026-12-11 12:03:41.669 - |INFO| - [tb_gateway_remote_configurator.py] - tb_gateway_remote_configurator - _process_config_request - 258 - Remote configuration received, key: ['active_connectors']
2026-12-11 12:05:05.872 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_connect - 408 - gh-mqtt connected to host.docker.internal:1883 - successfully.
2026-12-11 12:20:23.609 - |INFO| - [tb_gateway_remote_configurator.py] - tb_gateway_remote_configurator - _process_config_request - 258 - Remote configuration received, key: ['gh-mqtt']
2026-12-11 12:20:23.623 - |INFO| - [mqtt_connector.py] - mqtt_connector - close - 389 - gh-mqtt has been stopped.
2026-12-11 12:20:23.629 - |INFO| - [mqtt_connector.py] - mqtt_connector - load_handlers - 317 - Number of accepted mapping handlers: 1
2026-12-11 12:20:23.643 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_connect - 408 - gh-mqtt connected to host.docker.internal:1883 - successfully.
2026-12-11 12:20:23.648 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_subscribe - 531 - "gh-mqtt" subscription success to topic tele/gh-node-b/SENSOR, subscription message id = 1
```

The 12:20 log shows an earlier setup stage with one mapping and default example request handlers.

## Telemetry from physical Node B

The built-in JSON converter extracted the nested DHT20 and ADC readings from `tele/gh-node-b/SENSOR` and mapped them to the CoreIOT device `gh-node-b` under the `greenhouse-node` profile.

| CoreIOT key | Source | Type |
| --- | --- | --- |
| temperature | `${DHT20.Temperature}` | Double |
| humidity | `${DHT20.Humidity}` | Double |
| soil_raw | `${ANALOG.A1}` | Integer |

Real broker payload excerpt (local subscriber timestamp and Tasmota embedded timestamp preserved):

```text
2026-12-11T19:47:06+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:47:04","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.15,"Humidity":44.62},"TempUnit":"C"}
2026-12-11T19:47:15+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:47:13","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.18,"Humidity":44.59},"TempUnit":"C"}
```

CoreIOT screenshot transcription, node `gh-node-b`, Latest telemetry:

| Last update (GMT+7) | Key | Value |
| --- | --- | --- |
| 19:21:45 | humidity | 43.09 |
| 19:21:45 | soil_raw | 3895 |
| 19:21:45 | temperature | 30.34 |

The sub-device appeared automatically in the device list as Active under the `greenhouse-node` profile. Selected Gateway counters at 12:20:50.287 UTC

```text
connectorMsgsReceived: 3
convertersMsgProcessed: 3
convertersTsProduced: 9
platformMsgPushed: 3
platformTsProduced: 9
storageMsgCount: 0
```

These are 3 sensor messages with 3 telemetry keys each.

The ADC reading was raw, and soil calibration remains open. The embedded Tasmota `Time` was offset from the Pi clock.

## Simulated Node A telemetry

Simulated messages on `gh/node-a/telemetry` exercised the second device mapping and created `gh-node-a` under the same profile before the physical controller and outputs were connected.

Representative simulated payload used:

```json
{"pump":0,"fan":0,"mode":"manual","simulated":true}
```

CoreIOT screenshot transcription at 19:28:22 GMT+7:

| Key | Value |
| --- | --- |
| fan | 0 |
| mode | manual |
| pump | 0 |
| simulated | true |

Physical Node A sensor acquisition, motor control, calibration, and local safety remain unverified.

## RPC forwarding to Node A

The `gh-node-a` mappings for `setFan`, `setPump`, and `setMode` were tested by sending raw JSON parameters from the CoreIOT RPC debug terminal and capturing the commands on Mosquitto. The commands were non-retained to avoid replay on reconnect.

Terminal output excerpt:

```text
QoS=0 Retain=0 Topic=gh/node-a/cmd Payload={"method":"setFan","params":{"on":false,"source":"rule"}}
QoS=0 Retain=0 Topic=gh/node-a/cmd Payload={"method":"setPump","params":{"on":true,"duration_s":10,"source":"rule"}}
QoS=0 Retain=0 Topic=gh/node-a/cmd Payload={"method":"setPump","params":{"on":false}}
QoS=0 Retain=0 Topic=gh/node-a/cmd Payload={"method":"setMode","params":{"mode":"manual"}}
```

CoreIOT RPC debug terminal excerpt:

```text
gh-node-a> setPump {"on":true,"duration_s":10,"source":"rule"}
"{\"success\": true}"

gh-node-a> setPump {"on":false}
"{\"success\": true}"

gh-node-a> setMode {"mode":"manual"}
"{\"success\": true}"
```

The first attempt sent an escaped JSON string as `params`. Observed payload

```json
{"method":"setFan","params":"{\"on\":false,\"source\":\"rule\"}"}
```

An unquoted parameter expression corrected `params` to a JSON object.

```json
{"method":"setFan","params":{"on":false,"source":"rule"}}
```

The capture verifies forwarding at QoS 0 with retain false. The debug terminal's success response confirms Gateway forwarding. Physical execution and acknowledgement remain unverified.

A fresh-subscription replay check initially failed authentication because the terminal password variable was unset. The later confirmation covered forwarding. The source record contains no successful replay-check transcript.

## SQLite buffering and historical backfill

To test SQLite buffering and historical backfill, I enabled SQLite in Gateway General Configuration and blocked the container's outbound cloud MQTT connection. LAN access and local Mosquitto traffic stayed up.

Selected effective storage configuration:

```json
{
  "type": "sqlite",
  "data_file_path": "./data/",
  "messages_ttl_check_in_hours": 1,
  "messages_ttl_in_days": 7,
  "max_read_records_count": 10,
  "size_limit": 64,
  "max_db_amount": 3,
  "oversize_check_period": 1,
  "writing_batch_size": 1
}
```

Gateway logs, UTC:

```text
2026-12-11 12:45:56.694 - |INFO| - [sqlite_event_storage.py] - sqlite_event_storage - __init__ - 36 - Sqlite Storage initializing...
2026-12-11 12:45:56.695 - |INFO| - [sqlite_event_storage.py] - sqlite_event_storage - __ensure_data_folder_exists - 137 - Created directory ./data
2026-12-11 12:47:45.303 - |INFO| - [tb_device_mqtt.py] - tb_device_mqtt - _on_disconnect - 591 - MQTT client was disconnected by client with reason code 128 (Unspecified error)
2026-12-11 12:47:56.693 - |WARNING| - [tb_device_mqtt.py] - tb_device_mqtt - _publish_data - 1211 - Waiting for connection to be established before sending data to ThingsBoard!
2026-12-11 12:48:06.698 - |WARNING| - [tb_device_mqtt.py] - tb_device_mqtt - _publish_data - 1211 - Waiting for connection to be established before sending data to ThingsBoard!
2026-12-11 12:49:56.764 - |WARNING| - [tb_device_mqtt.py] - tb_device_mqtt - _publish_data - 1211 - Waiting for connection to be established before sending data to ThingsBoard!
2026-12-11 12:50:24.501 - |INFO| - [tb_client.py] - tb_client - _on_connect - 381 - MQTT client connected to platform app.coreiot.io: 1883
```

TCP connectivity check after reconnect

```text
Cloud TCP OK
```

Windows ping to the Pi at 172.20.10.2 during the test

```text
Packets: Sent = 4, Received = 4, Lost = 0 (0% loss),
Approximate round trip times in milli-seconds:
    Minimum = 5ms, Maximum = 12ms, Average = 7ms
```

Local sensor log during the test (selected exact records):

```text
2026-12-11T19:47:45+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:47:44","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.25,"Humidity":44.47},"TempUnit":"C"}
2026-12-11T19:47:55+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:47:53","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.25,"Humidity":44.45},"TempUnit":"C"}
2026-12-11T19:48:05+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:04","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.26,"Humidity":44.47},"TempUnit":"C"}
2026-12-11T19:48:15+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:13","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.25,"Humidity":44.48},"TempUnit":"C"}
2026-12-11T19:48:25+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:24","ANALOG":{"A1":3895},"DHT20":{"Temperature":29.28,"Humidity":44.54},"TempUnit":"C"}
2026-12-11T19:48:35+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:34","ANALOG":{"A1":3895},"DHT20":{"Temperature":30.14,"Humidity":68.27},"TempUnit":"C"}
2026-12-11T19:48:45+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:43","ANALOG":{"A1":3895},"DHT20":{"Temperature":30.21,"Humidity":68.68},"TempUnit":"C"}
2026-12-11T19:48:55+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:48:54","ANALOG":{"A1":3895},"DHT20":{"Temperature":30.33,"Humidity":57.52},"TempUnit":"C"}
2026-12-11T19:49:05+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:49:04","ANALOG":{"A1":3895},"DHT20":{"Temperature":30.28,"Humidity":51.00},"TempUnit":"C"}
2026-12-11T19:49:15+0700 tele/gh-node-b/SENSOR {"Time":"2026-12-11T13:49:13","ANALOG":{"A1":3895},"DHT20":{"Temperature":30.17,"Humidity":47.44},"TempUnit":"C"}
```

Gateway statistics after reconnect (selected fields from actual lines):

| Log time (UTC) | Local time | storageMsgPulled | storageMsgCount | platformMsgPushed | platformTsProduced |
| --- | --- | ---: | ---: | ---: | ---: |
| 12:50:24.515 | 19:50:24 | 0 | 16 | 0 | 0 |
| 12:51:24.524 | 19:51:24 | 22 | 0 | 22 | 66 |
| 12:52:24.534 | 19:52:24 | 6 | 0 | 6 | 18 |

The 22 pushed records are consistent with 16 queued records plus 6 new readings. The 66 telemetry values correspond to 22 records with 3 keys each. This interpretation comes from the counters. Record-by-record reconciliation remains open.

The CoreIOT time-series chart in `image(20261211-125843).png` shows `gh-node-b` from 19:47:00–19:51:00 local time with aggregation disabled. A humidity peak near 68–69% matches the local readings during the disconnect and supports historical backfill to the period of the outage. The visible tooltip at 19:50:05.327 shows 30.27 °C and 66.27%. The earlier 68.68% sample is in the subscriber log above.

The logged cloud disconnection lasted approximately 2 minutes 39 seconds and the test used only physical Node B. A three-minute WAN isolation test with both physical nodes and record-by-record timestamp comparison remains open.

## SQLite volume migration

The mount inspection located SQLite under `/data`. To preserve the WAL-mode database across container recreations, I stopped the Gateway, backed up the entire directory, and copied it into a named volume before recreating the container.

Before migration, inspection showed three mounts:

```text
volume /var/lib/docker/volumes/tb-gw-config/_data -> /thingsboard_gateway/config
volume /var/lib/docker/volumes/tb-gw-extensions/_data -> /thingsboard_gateway/extensions
volume /var/lib/docker/volumes/tb-gw-logs/_data -> /thingsboard_gateway/logs
```

SQLite files found under `/data`

```text
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ sudo docker exec tb-gateway ls -lah /data
total 2.1M
drwxr-xr-x 2 root root 4.0K Dec 11 12:45 .
drwxr-xr-x 1 root root 4.0K Dec 11 12:45 ..
-rw-r--r-- 1 root root 4.0K Dec 11 12:45 data.db
-rw-r--r-- 1 root root  32K Dec 11 13:03 data.db-shm
-rw-r--r-- 1 root root 2.1M Dec 11 13:03 data.db-wal
```

Before stopping the Gateway, the 13:32:24.877 UTC statistic showed `storageMsgCount: 0`, `storageMsgPulled: 6`, `platformMsgPushed: 6`.

Backup and volume migration excerpt:

```text
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ sudo docker stop -t 30 tb-gateway
tb-gateway
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ sudo docker cp -a tb-gateway:/data/. "$BACKUP/data/"
Successfully copied 4.17MB to /home/owen/tb-gw-backup.TPMVLK/data/
```

Output from the one-off Compose copy into the new volume

```text
[+] run 2/2
 ✔ Volume tb-gw-data                                 Created
 ✔ Container thingsboard-tb-gateway-run-e831c25c0064 Created
total 4.0M
-rw-r--r-- 1 root root  16K Dec 11 13:20 data.db
-rw-r--r-- 1 root root  32K Dec 11 13:45 data.db-shm
-rw-r--r-- 1 root root 4.0M Dec 11 13:46 data.db-wal
```

After Compose up and container recreation:

```text
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ sudo docker compose --env-file ../.env up -d --pull never
[+] up 1/1
 ✔ Container tb-gateway Started
owen@owennn-gateway:~/projects/greenhouse-iot/gateway/thingsboard $ sudo docker inspect tb-gateway --format '{{range .Mounts}}{{println .Name "->" .Destination}}{{end}}'
tb-gw-data -> /data
tb-gw-config -> /thingsboard_gateway/config
tb-gw-extensions -> /thingsboard_gateway/extensions
tb-gw-logs -> /thingsboard_gateway/logs
```

Gateway logs after recreation:

```text
2026-12-11 13:46:39.894 - |INFO| - [sqlite_event_storage.py] - sqlite_event_storage - __init__ - 36 - Sqlite Storage initializing...
2026-12-11 13:46:39.910 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - __init__ - 169 - ThingsBoard IoT gateway version: 3.8.5
2026-12-11 13:46:39.956 - |INFO| - [mqtt_connector.py] - mqtt_connector - load_handlers - 317 - Number of accepted mapping handlers: 2
2026-12-11 13:46:39.956 - |INFO| - [mqtt_connector.py] - mqtt_connector - load_handlers - 317 - Number of accepted serverSideRpc handlers: 3
2026-12-11 13:46:39.963 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_connect - 408 - gh-mqtt connected to host.docker.internal:1883 - successfully.
2026-12-11 13:46:39.975 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_subscribe - 531 - "gh-mqtt" subscription success to topic tele/gh-node-b/SENSOR, subscription message id = 1
2026-12-11 13:46:40.360 - |INFO| - [tb_client.py] - tb_client - _on_connect - 381 - MQTT client connected to platform app.coreiot.io: 1883
2026-12-11 13:46:41.273 - |INFO| - [tb_gateway_service.py] - tb_gateway_service - __init__ - 287 - Gateway started.
```

At 13:47:41.276 UTC the regular statistics showed (selected fields):

```text
storageMsgPulled: 6
storageMsgCount: 0
platformMsgPushed: 6
platformTsProduced: 18
connectorMsgsReceived: 6
```

The startup logs confirm recovery of the existing configuration, mappings, and RPC handlers after the database directory was moved. The queue was empty before migration, so persistence across recreation with pending records remains unverified.

## Configuration backups and templates

To retain a private recovery copy and share reusable configuration safely, I exported and validated the active Gateway and connector JSON outside Git, then generated sanitized examples for the repository.

Backup output:

```text
/home/owen/tb-gw-config.nlUjK1
total 8.0K
-rw------- 1 owen owen 3.1K Dec 11 21:15 ghMqtt.json
-rw------- 1 owen owen 2.1K Dec 11 21:15 tb_gateway.json
tb_gateway.json: ['thingsboard', 'storage', 'grpc', 'connectors']
ghMqtt.json: ['broker', 'mapping', 'requestsMapping', 'logLevel', 'name', 'enableRemoteLogging', 'id', 'configVersion']
```

Template generation output:

```text
Generated: tb_gateway.example.json
Generated: ghMqtt.example.json
Generated: docker-compose.example.yml
```

Repository file listing after copying:

```text
-rw-rw-r-- 1 owen owen 1.4K Dec 11 21:21 docker-compose.example.yml
-rw------- 1 owen owen 3.1K Dec 11 21:20 ghMqtt.example.json
-rw------- 1 owen owen 2.1K Dec 11 21:20 tb_gateway.example.json
```

Git checks:

```text
$ git check-ignore docker-compose.yml tb_gateway.json ghMqtt.json ../.env
docker-compose.yml
../.env
$ git ls-files -- docker-compose.yml tb_gateway.json ghMqtt.json ../.env
```

At the time of the check, `git ls-files` returned no entries for the live files. The runtime JSON files were stored outside the checkout, and the example files were still untracked.

The original examples predated the LWT mappings, Shared Attributes, and custom statistics settings. The two JSON templates were refreshed from the 2026-12-17 Pi export. The [deployment guide](deployment-and-configuration.md#configuration-snapshots-and-runtime-differences) records the differences still visible in the checkout.

## Physical Node B power cycle

Before changing CoreIOT's status mappings, I subscribed to Node B's LWT topic, unplugged the physical ESP32, and reconnected it to capture the broker events.

Actual subscriber output:

```text
Time=2026-12-11T21:49:20+0700 QoS=0 Retain=1 Topic=tele/gh-node-b/LWT Payload=Online
Time=2026-12-11T21:50:11+0700 QoS=1 Retain=0 Topic=tele/gh-node-b/LWT Payload=Offline
Time=2026-12-11T21:50:19+0700 QoS=0 Retain=0 Topic=tele/gh-node-b/LWT Payload=Online
```

The initial `Retain=1` shows that a new subscriber received stored status. The `Retain=0` flag on later live deliveries leaves open whether the broker also stored those publications.

## LWT adapter and CoreIOT device state

### Investigation and implementation decision

To see why one status topic could interfere with disconnect handling, I inspected the installed MQTT connector.

```bash
sudo docker exec tb-gateway sed -n '610,755p' /thingsboard_gateway/connectors/mqtt/mqtt_connector.py
```

Relevant control-flow excerpt:

```python
request_handled, content = self.__process_connect(message, content)
if request_handled:
    continue

request_handled, content = self.__process_disconnect(message, content)
if request_handled:
    continue
```

The installed `__process_connect` matches handlers by message topic and returns `True` after handling a match. With both handlers on the original LWT topic, Connect would take precedence. Tasmota publishes both `Online` and `Offline` on that topic.

I added `gateway/thingsboard/lwt_adapter.py` to split the events. It subscribes to `gh/node-a/status` and `tele/gh-node-b/LWT`, normalizes the payloads, then publishes to `gh/gateway/status/<device>/online` or `.../offline` with QoS 1 and retain false. The adapter uses only local Mosquitto credentials. The tested Node B Connect and Disconnect mappings both use the constant device name `gh-node-b`.

Foreground adapter output:

```text
LWT adapter connected to Mosquitto
gh-node-b: online -> gh/gateway/status/gh-node-b/online
gh-node-b: offline -> gh/gateway/status/gh-node-b/offline
gh-node-b: online -> gh/gateway/status/gh-node-b/online
```

Remote configuration and Gateway logs:

```text
2026-12-11 14:56:51.278 - |INFO| - [tb_gateway_remote_configurator.py] - tb_gateway_remote_configurator - _process_config_request - 258 - Remote configuration received, key: ['gh-mqtt']
2026-12-11 14:56:51.297 - |INFO| - [mqtt_connector.py] - mqtt_connector - load_handlers - 317 - Number of accepted connectRequests handlers: 1
2026-12-11 14:56:51.298 - |INFO| - [mqtt_connector.py] - mqtt_connector - load_handlers - 317 - Number of accepted disconnectRequests handlers: 1
2026-12-11 14:56:51.356 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_subscribe - 531 - "gh-mqtt" subscription success to topic gh/gateway/status/gh-node-b/online, subscription message id = 3
2026-12-11 14:56:51.358 - |INFO| - [mqtt_connector.py] - mqtt_connector - _on_subscribe - 531 - "gh-mqtt" subscription success to topic gh/gateway/status/gh-node-b/offline, subscription message id = 4
2026-12-11 14:57:21.914 - |INFO| - [mqtt_connector.py] - mqtt_connector - __process_disconnect - 735 - Disconnecting device gh-node-b of type default
2026-12-11 14:57:22.116 - |INFO| - [mqtt_connector.py] - mqtt_connector - __process_connect - 715 - Connecting device gh-node-b of type greenhouse-node
2026-12-11 14:58:08.229 - |INFO| - [mqtt_connector.py] - mqtt_connector - __process_disconnect - 735 - Disconnecting device gh-node-b of type default
```

### Cloud state behavior

CoreIOT initially still showed Active after recording a disconnect because device activity expires separately from connection events. For the 10-second telemetry interval, the test set the per-device `inactivityTimeout` server attribute to the integer `30000`, in milliseconds.

**Screenshot transcription: `image(20261211-150129).png`**

| Key | Value | Last update local time |
| --- | --- | --- |
| active | false | 22:01:09 |
| inactivityAlarmTime | 1797001269112 | 22:01:09 |
| inactivityTimeout | 30000 | 22:01:09 |
| lastActivityTime | 1797001088304 | 21:58:10 |
| lastConnectTime | 1797001042203 | 21:57:22 |
| lastDisconnectTime | 1797001088324 | 21:58:08 |

The disconnect time matches the actual Gateway log once UTC is converted to local time.

**Screenshot transcription: `image(20261211-150312).png`**

| Key | Value | Last update local time |
| --- | --- | --- |
| active | true | 22:01:54 |
| lastConnectTime | 1797001314489 | 22:01:54 |
| lastActivityTime | 1797001375177 | 22:02:55 |
| lastDisconnectTime | 1797001375194 | 22:02:55 |

The second screenshot records activity returning at 22:01:54 and a later disconnect.

The Node A status mappings and a physical Node A power-cycle check remain open.

## LWT adapter service startup

Enabling `gh-lwt-adapter.service` at boot lets the adapter handle status events independently of the terminal.

Terminal output:

```text
owen@owennn-gateway:~/projects/greenhouse-iot $ sudo systemctl enable --now gh-lwt-adapter.service
Created symlink '/etc/systemd/system/multi-user.target.wants/gh-lwt-adapter.service' → '/etc/systemd/system/gh-lwt-adapter.service'.
owen@owennn-gateway:~/projects/greenhouse-iot $ systemctl is-enabled gh-lwt-adapter
enabled
owen@owennn-gateway:~/projects/greenhouse-iot $ systemctl is-active gh-lwt-adapter
active
owen@owennn-gateway:~/projects/greenhouse-iot $ sudo journalctl -u gh-lwt-adapter -n 20 --no-pager
Dec 11 22:05:22 owennn-gateway systemd[1]: Started gh-lwt-adapter.service - Greenhouse MQTT LWT Status Adapter.
Dec 11 22:05:22 owennn-gateway python[20851]: LWT adapter connected to Mosquitto
Dec 11 22:05:22 owennn-gateway python[20851]: gh-node-b: offline -> gh/gateway/status/gh-node-b/offline
```

On startup, the adapter processed the retained original Node B LWT. Its derived events are non-retained, so automatic state reconciliation after a Gateway-only restart or connector reload remains unverified. If state needs to be replayed, the proposed manual workaround is to restart the adapter after the connector has subscribed.

## Node B telemetry period

The connector maps the CoreIOT Shared Attribute `tele_period_s` to Tasmota's MQTT `TelePeriod` command. The test checked both Tasmota's reply and the subscriber timestamps to confirm the actual publish interval.

Final intended mapping:

```json
{
  "deviceNameFilter": "^gh-node-b$",
  "attributeFilter": "^tele_period_s$",
  "topicExpression": "cmnd/gh-node-b/TelePeriod",
  "valueExpression": "${attributeValue}",
  "retain": false
}
```

The initial diagnostic showed that the topic and value expressions were reversed. Correcting them restored command routing.

Representative actual MQTT log before and after changes:

```text
Time=2026-12-11T22:14:00+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:00","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.87,"Humidity":48.88},"TempUnit":"C"}
Time=2026-12-11T22:14:10+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:09","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.87,"Humidity":48.98},"TempUnit":"C"}
Time=2026-12-11T22:14:18+0700 Topic=cmnd/gh-node-b/TelePeriod Payload=12
Time=2026-12-11T22:14:18+0700 Topic=stat/gh-node-b/RESULT Payload={"TelePeriod":12}
Time=2026-12-11T22:14:26+0700 Topic=cmnd/gh-node-b/TelePeriod Payload=5
Time=2026-12-11T22:14:27+0700 Topic=stat/gh-node-b/RESULT Payload={"TelePeriod":10}
Time=2026-12-11T22:14:27+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:27","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.85,"Humidity":48.82},"TempUnit":"C"}
Time=2026-12-11T22:14:37+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:36","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.80,"Humidity":48.86},"TempUnit":"C"}
Time=2026-12-11T22:14:47+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:46","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.78,"Humidity":48.86},"TempUnit":"C"}
Time=2026-12-11T22:14:50+0700 Topic=cmnd/gh-node-b/TelePeriod Payload=15
Time=2026-12-11T22:14:50+0700 Topic=stat/gh-node-b/RESULT Payload={"TelePeriod":15}
Time=2026-12-11T22:14:50+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:14:50","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.80,"Humidity":48.93},"TempUnit":"C"}
Time=2026-12-11T22:15:05+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:15:05","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.80,"Humidity":48.96},"TempUnit":"C"}
Time=2026-12-11T22:15:20+0700 Topic=tele/gh-node-b/SENSOR Payload={"Time":"2026-12-11T16:15:19","ANALOG":{"A1":3895},"DHT20":{"Temperature":28.78,"Humidity":48.92},"TempUnit":"C"}
```

Tasmota clamped the 5-second request to 10 seconds and acknowledged the 15-second request. The next two intervals were exactly 15 seconds by subscriber receipt time. Constrain the CoreIOT attribute to supported Tasmota values and adjust the inactivity timeout if the publish period increases.

The CoreIOT Shared Attributes page in `image(20261211-150936).png` shows `tele_period_s = 15` for `gh-node-b`. The MQTT log above records Tasmota applying the value.

Restoring the demo period to 10 seconds was suggested. The restored setting remains unverified.

## Gateway health statistics

The Gateway's built-in Statistics Service runs custom commands for Pi uptime, CPU temperature, and the number of connected downstream devices. It reports the metrics over the existing CoreIOT connection.

The native Client Attributes page showed `Version = 3.8.5`, `totalDisk = 56.8G`, and `totalMemory = 3.7G`. Native telemetry included `machineStats`, `serviceStats`, and `connectorsStats`.

Read-only host metric check from inside the container:

```text
Uptime:
12860.58 50282.28
CPU temperature:
41868
```

The running container could read Pi uptime and CPU temperature (41.868 °C) without privileged mode or an extra thermal volume.

The connected-device state file originally returned:

```text
Data type: dict
Entries: 1
{'gh-node-b': {'connectorId': '9bcbb86e-76c2-4fb1-8a0a-42a5c4c2893e', 'connectorName': 'gh-mqtt', 'deviceType': 'greenhouse-node', 'disconnected': False, 'renaming': None}}
```

In the installed source, `__send_custom_command_statistics()` calls `self._gateway.send_telemetry()`, and `__send_general_machine_state()` calls `self._gateway.send_attributes()`. The custom commands therefore publish telemetry.

General Statistics and Custom Statistics each ran every 60 seconds, with a 5-second timeout per command.

Configured custom commands:

| Timeseries key | Command |
| --- | --- |
| uptime | `awk '{print int($1)}' /proc/uptime` |
| cpu_temp | `awk '{printf "%.2f\n", $1/1000}' /sys/class/thermal/thermal_zone0/temp` |
| connected_devices | See command below |

```bash
python3 -c 'import json; d=json.load(open("/thingsboard_gateway/config/connected_devices.json")); print(sum(1 for v in d.values() if v.get("disconnected") is False))'
```

Screenshot transcription from the actual CoreIOT Latest telemetry table:

| Last update local time | uptime (seconds) | cpu_temp (°C) | connected_devices |
| --- | ---: | ---: | ---: |
| 22:33:44 | 13502.0 | 41.38 | 1.0 |
| 22:34:44 | 13562.0 | 38.95 | 1.0 |
| 22:35:43 | 13622.0 | 39.43 | 0.0 |

The samples in `image(20261211-153401).png`, `image(20261211-153451).png`, and `image(20261211-153552).png` show all three metrics and the count dropping from 1 to 0. I later confirmed that the count returned to 1 after Node B reconnected. The record contains no screenshot or exact timestamp for that final sample.

A lowercase `version` client attribute and a Rule Engine branch that copies the custom telemetry to client attributes remain proposals.

## What I still need to verify

The table relates the PoC evidence to the project plan's acceptance checks.

| Plan item | Status | Verified evidence and outstanding checks |
| --- | --- | --- |
| T08 / U4 — Gateway integration | Partial PoC evidence | [Physical Node B readings](#telemetry-from-physical-node-b), [simulated Node A telemetry](#simulated-node-a-telemetry), [RPC forwarding](#rpc-forwarding-to-node-a), and [Node B status changes](#lwt-adapter-and-coreiot-device-state) were observed. Physical Node A integration and power-cycle behavior, actuator feedback, and the dashboard-to-broker limit of 2 seconds remain unverified. |
| T15 / U9 — Gateway synchronization | Partial PoC evidence | [Remote connector configuration](#mosquitto-connector-and-remote-configuration), [the Node B interval change](#node-b-telemetry-period), [backfill after a 2-minute 39-second cloud outage with Node B](#sqlite-buffering-and-historical-backfill), and [health telemetry](#gateway-health-statistics) were observed. The three-minute outage with both physical nodes, timestamp and record comparison, recovery after a Gateway-only restart, and the required client attributes remain open. The [volume migration](#sqlite-volume-migration) started with an empty queue. |
| U10 — Gateway Web UI | Planned | The [LAN Web UI](architecture-and-decisions.md#message-paths) has no implementation or outage test in this record. Acceptance requires live readings from both nodes and Node A control while the Internet is unavailable. |

- Bring up physical Node A, including telemetry, reconnection, mode and shared settings, status, and actual pump and fan feedback. Exercise the runtime limit and local safety interlocks.
- Calibrate the soil sensors and check validity handling before using readings for control.
- Repeat the outage check for at least three minutes with both physical nodes, compare each source and recovered record and timestamp, and test whether pending records survive a controlled container recreation.
- Check that CoreIOT state converges when only the Gateway restarts. Decide which health values should also be stored as client attributes.
- Build and exercise the Local Web UI over the LAN during a cloud outage, including status, readings, actuator controls, cloud connectivity, and queue length.
- Verify the custom statistics definitions in the separate `statistics.json` file and confirm credential rotation separately.
