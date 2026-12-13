#!/bin/bash
# Run as the Pi user after prepare.sh. Never source the complete Gateway .env.
set -euo pipefail
cd "$(dirname "$0")/.."
umask 077
test -x .venv/bin/python || { echo "Run bash web/prepare.sh first"; exit 1; }
LAN_IP=${1:-$(ip -4 route get 1.1.1.1 | awk '{for(i=1;i<=NF;i++) if($i=="src") print $(i+1)}')}
broker_env=${2:-"$HOME/projects/greenhouse-iot/gateway/.env"}
test -r "$broker_env" || { echo "Cannot read the local broker configuration"; exit 1; }
tmp=$(mktemp -d)
trap 'rm -f "$tmp/web.env"; rmdir "$tmp"' EXIT
.venv/bin/python -B web/configure.py "$LAN_IP" "$broker_env" "$tmp/web.env"

sudo -v
if ! sudo systemctl is-active --quiet gh-web && [ -n "$(ss -H -ltn 'sport = :8080')" ]; then
  echo "Port 8080 in use. Leaving the existing service alone."
  exit 1
fi
if ! getent passwd gh-web >/dev/null; then
  sudo useradd --system --user-group --no-create-home --shell /usr/sbin/nologin gh-web
fi
if id -nG gh-web | grep -qw docker; then
  echo "Refusing to use a web account with Docker privileges"
  exit 1
fi
sudo install -d -m 0755 /opt/gh-web /opt/gh-web/web
sudo install -d -m 0750 -o root -g gh-web /etc/gh-web
sudo install -m 0600 -o root -g root "$tmp/web.env" /etc/gh-web/web.env
sudo install -m 0644 -o root -g root web/{__init__,auth,commands,main,manage_users,mqtt_client,state,gateway_monitor}.py /opt/gh-web/web/
sudo cp -R --no-preserve=ownership web/static /opt/gh-web/web/
sudo chmod -R a+rX /opt/gh-web/web/static
# Use the venv interpreter directly. No dependency on shell entry-point shebangs.
sudo mkdir -p /opt/gh-web/venv
sudo cp -R --no-preserve=ownership .venv/. /opt/gh-web/venv/
sudo chmod -R a+rX /opt/gh-web/venv
if ! sudo /usr/bin/python3 -I -B /opt/gh-web/web/gateway_monitor.py --check; then
  echo "SQLite check failed. Disk queue status unavailable until the volume/schema is readable." >&2
fi
if ! sudo test -f /etc/gh-web/users.json; then
  sudo /opt/gh-web/venv/bin/python -I -B /opt/gh-web/web/manage_users.py
fi
sudo install -m 0644 systemd/gh-{gateway-monitor,web}.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable gh-gateway-monitor gh-web
sudo systemctl restart gh-gateway-monitor gh-web
sleep 4
sudo systemctl is-active gh-gateway-monitor gh-web
curl --fail --silent --show-error --max-time 5 "http://$LAN_IP:8080/" -o /dev/null
echo "Greenhouse: http://$LAN_IP:8080/"
.venv/bin/python -B -m web.check "$broker_env"
