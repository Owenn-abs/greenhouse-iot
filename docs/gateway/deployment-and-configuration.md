# Deployment and configuration

## Verified Raspberry Pi environment

| Component | Observed setup |
| --- | --- |
| Host | Raspberry Pi 4 Model B, 4 GB RAM, Raspberry Pi OS Lite 64-bit (Debian 13 Trixie, ARM64) |
| Container runtime | Docker Engine 29.10.2 and Docker Compose 5.8.1 |
| Gateway | Container `tb-gateway`, image `thingsboard/tb-gateway:3.8-stable`, observed application version `3.8.5` |
| Broker | Mosquitto 2.0.21 on the Pi host as `mosquitto.service`, authenticated MQTT on port `1883` |
| CoreIOT | Gateway-enabled device `gh-gateway`, MQTT endpoint `app.coreiot.io:1883`, access-token authentication, Remote Configuration enabled |
| MQTT connector | `gh-mqtt`, MQTT 3.1.1, client ID `gh-tb-connector`, broker `host.docker.internal:1883` with basic authentication |

The Gateway container uses Docker bridge networking and reaches the Pi's Mosquitto listener through the `host.docker.internal:host-gateway` mapping. Keep that listener reachable from the node LAN and the Docker bridge. Because the image tag is mutable, use the tested local image for routine restarts and check the application version before replacing it. [ARM64 image pull](gateway-evidence.md#docker-on-raspberry-pi) · [Gateway startup log](gateway-evidence.md#gateway-startup-and-coreiot-connection) · [Broker connection](gateway-evidence.md#mosquitto-connector-and-remote-configuration)

## Persistent volumes

| Named volume | Container path | Contents |
| --- | --- | --- |
| `tb-gw-config` | `/thingsboard_gateway/config` | Gateway and connector configuration, custom statistics configuration when present, and runtime device state |
| `tb-gw-extensions` | `/thingsboard_gateway/extensions` | Extension files installed in the Gateway |
| `tb-gw-logs` | `/thingsboard_gateway/logs` | Gateway application and connector logs |
| `tb-gw-data` | `/data` | SQLite queue directory |

The tested SQLite configuration resolves `./data/` to `/data/` inside the container. The database at `/data/data.db` uses write-ahead logging and can create `data.db-wal` and `data.db-shm`. To keep those files together across container recreations, the Pi migration stopped the Gateway and copied the entire directory from a cold backup into a dedicated volume. The queue was empty during the migration. [Storage settings and outage logs](gateway-evidence.md#sqlite-buffering-and-historical-backfill) · [Migration and restart logs](gateway-evidence.md#sqlite-volume-migration)

The named volumes are independent of the container. Routine recreation reattaches them by name. Use `docker compose stop` for maintenance and preserve the volumes during recovery. `docker compose down -v` and volume pruning can remove data needed for recovery. [Docker volume lifecycle](https://docs.docker.com/engine/storage/volumes/#a-volumes-lifecycle)

## Configuration snapshots and runtime differences

The example files were exported before the later LWT, Shared Attribute, and custom-statistics changes. [Template generation and Git checks](gateway-evidence.md#configuration-backups-and-templates) · [Status mappings](gateway-evidence.md#lwt-adapter-and-coreiot-device-state) · [Attribute mapping](gateway-evidence.md#node-b-telemetry-period) · [Statistics settings](gateway-evidence.md#gateway-health-statistics)

| Checked-in file | What it captures | Difference or next step |
| --- | --- | --- |
| [`docker-compose.example.yml`](../../gateway/thingsboard/docker-compose.example.yml) | Image, host mapping, the four named volumes, and `TB_GW_ACCESS_TOKEN=${COREIOT_ACCESS_TOKEN}` | Use the ignored `docker-compose.yml` for a Pi deployment. The example also publishes port `5000` for an optional REST connector. The greenhouse MQTT routes use the broker connection. |
| [`tb_gateway.example.json`](../../gateway/thingsboard/tb_gateway.example.json) | Platform host, blank token, Remote Configuration, SQLite, and `gh-mqtt` as the connector | General Statistics is set to 60 seconds. Custom Statistics is enabled in the example with a 3600-second period, while the Pi test received the custom metrics every 60 seconds. The custom command definitions are absent from this checkout. |
| [`ghMqtt.example.json`](../../gateway/thingsboard/ghMqtt.example.json) | Blank broker password, two JSON telemetry mappings, and three one-way RPC mappings | `connectRequests`, `disconnectRequests`, and `attributeUpdates` are empty. The tested LWT routing and `tele_period_s` downlink require runtime configuration. |
| [`.env.example`](../../gateway/.env.example) | Variable names and nonsecret defaults | Fill credentials in the ignored `gateway/.env` on the Pi. |

The adapter reads `MQTT_HOST` and `MQTT_PORT`, defaulting to `localhost:1883`, and requires `MQTT_USERNAME` and `MQTT_PASSWORD`. The Docker connector has its own broker configuration in the active `ghMqtt.json`. The Compose example uses `COREIOT_ACCESS_TOKEN` from `gateway/.env` when run with `--env-file ../.env`. It sets the endpoint directly with `TB_GW_HOST` and `TB_GW_PORT`. The environment example also lists `COREIOT_HOST` and `COREIOT_PORT` as reference values and reserves `WEB_HOST` and `WEB_PORT` for planned web integration.

The root [`.gitignore`](../../.gitignore) covers `.env`, the live Compose file, Python virtual environments, and SQLite files ending in `.db`, `.db-wal`, and `.db-shm`. Live connector JSON, device state, and generic backup and log directories are outside the current ignore rules. Keep these in Docker volumes or private backups outside the worktree. The local ignored Compose copy contains an inline token. Replace it with the environment reference when updating the deployment, rotate the previously exposed token, and verify that the running Gateway authenticates with the replacement. Check the effective credential in the active configuration and in CoreIOT, since the deployment can retain initialized settings in its config volume.

## Start or update the Gateway

On an existing Pi, use the working local Compose file and keep a current backup of the config and data volumes. On a new Pi, use the examples to prepare the ignored deployment files and configure the existing gateway-enabled device in CoreIOT. Set up host Mosquitto and its credentials first. Use one active process per Gateway access token.

On startup, the tested image seeds default files if the configuration volume lacks `.firstlaunch`. Preserve that marker on an initialized volume. Once the Gateway is registered, apply the Gateway configuration, connector, and custom statistics definitions through Remote Configuration or from a known-good private backup. If starting from the examples, add the [LWT mappings](mqtt-integration.md#lwt-and-connection-status) and [Shared Attribute mapping](mqtt-integration.md#node-b-shared-attributes). Then confirm the active SQLite configuration and custom statistics interval. Check the effective settings before testing because Remote Configuration can apply platform-side changes after startup. [ThingsBoard 3.8.5 container startup script](https://github.com/thingsboard/thingsboard-gateway/blob/3.8.5/docker/Dockerfile#L33-L44)

Run the following on the Pi with the tested image already installed. Use `config -q` to validate Compose without displaying rendered credentials.

```sh
cd ~/projects/greenhouse-iot/gateway/thingsboard
systemctl is-active mosquitto
sudo docker compose --env-file ../.env config -q &&
  sudo docker compose --env-file ../.env up -d --pull never
sudo docker compose --env-file ../.env ps
sudo docker logs --since 2m tb-gateway
```

Check for successful SQLite initialization, connector subscriptions, and CoreIOT reconnection. Confirm that Node B telemetry resumes. Review any logs for credentials or private data before sharing them.

## LWT adapter service

The unit runs the adapter as `owen` from `/home/owen/projects/greenhouse-iot` using the checkout's `gateway/.venv`. Adjust the account and paths in the installed unit if the Pi setup differs. Systemd orders startup after `network-online.target`, Mosquitto, and Docker. Enabling the unit under `multi-user.target` starts it at boot, and `Restart=always` restarts it 3 seconds after an exit. The MQTT client retries the initial broker connection and resubscribes on reconnect. The adapter writes unbuffered status messages to the systemd journal. [Systemd unit](../../gateway/systemd/gh-lwt-adapter.service) · [Startup terminal output](gateway-evidence.md#lwt-adapter-service-startup)

From the Pi checkout, install the requirements and enable the service after provisioning the broker credentials and connector status mappings.

```sh
cd /home/owen/projects/greenhouse-iot
python3 -m venv gateway/.venv
gateway/.venv/bin/python -m pip install -r gateway/requirements.txt
sudo install -m 0644 gateway/systemd/gh-lwt-adapter.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now gh-lwt-adapter.service
systemctl is-active gh-lwt-adapter.service
sudo journalctl -u gh-lwt-adapter.service -n 50 --no-pager
```

## Back up and recover

The Pi tests covered a private export of active configuration files and a cold SQLite directory copy using `docker cp -a`, followed by container recreation with the new data volume. Save `tb_gateway.json` and `ghMqtt.json` before connector changes, along with `statistics.json` and any command files in use. [Original config export](gateway-evidence.md#configuration-backups-and-templates) · [Original cold copy and restart](gateway-evidence.md#sqlite-volume-migration)

The archive command below is a proposed maintenance procedure, unverified on the Pi. It stops the Gateway, then uses the installed image as a network-disabled helper with read-only volume mounts to archive the complete config, extensions, and SQLite directories. Run it in a maintenance window and keep the archive private because the active configuration can contain credentials. [Docker volume backup and restore](https://docs.docker.com/engine/storage/volumes/#back-up-restore-or-migrate-data-volumes)

```sh
cd ~/projects/greenhouse-iot/gateway/thingsboard
(
  set -eu
  umask 077
  backup_dir=$(mktemp -d "$HOME/gh-gateway-backup.XXXXXXXX")
  gateway_image=$(sudo docker inspect --format '{{.Image}}' tb-gateway)
  sudo docker compose --env-file ../.env stop tb-gateway
  sudo docker run --rm --pull never --network none --volumes-from tb-gateway:ro \
    --entrypoint tar "$gateway_image" -cf - -C / \
    thingsboard_gateway/config thingsboard_gateway/extensions data \
    > "$backup_dir/gateway-state.tar"
  tar -tf "$backup_dir/gateway-state.tar" >/dev/null
  printf 'Gateway backup saved in %s\n' "$backup_dir"
)
```

To bring back a stopped or removed Gateway, use the working Compose file and the same named volumes. Run the following after the backup attempt finishes, even if the archive failed. To restart a Gateway that is still running, first run `sudo docker compose --env-file ../.env stop tb-gateway` from the directory shown below. The subsequent `up` starts or recreates the container using the tested local image and existing volumes. [Recorded restart after the migration](gateway-evidence.md#sqlite-volume-migration)

```sh
cd ~/projects/greenhouse-iot/gateway/thingsboard
sudo docker compose --env-file ../.env config -q &&
  sudo docker compose --env-file ../.env up -d --pull never tb-gateway
sudo docker compose --env-file ../.env ps
sudo docker logs --since 2m tb-gateway
```

Check SQLite initialization, MQTT subscriptions, the CoreIOT connection, the queue, and live Node B telemetry after startup. If CoreIOT still shows stale device state once the connector has subscribed, a proposed workaround is to run `sudo systemctl restart gh-lwt-adapter.service` and check the journal and CoreIOT state. Adapter startup processed a retained Node B LWT during the Pi test. Recovery of device state after a Gateway-only restart remains unverified. [Adapter startup evidence](gateway-evidence.md#lwt-adapter-service-startup)

Restoring a full archive into fresh volumes is also proposed and unverified on the Pi. Stop the Gateway, stage the archive in fresh volumes with the same mount layout, and point a private Compose configuration at them. Preserve the original volumes for rollback, and restore the whole `data` directory together with any WAL companion files present in the snapshot. Before launch, check that the recovered connector, custom statistics settings, and credential match the intended CoreIOT deployment. Run the startup checks above and treat any restored pending records as historical when testing automation.
