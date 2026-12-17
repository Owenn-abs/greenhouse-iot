"""Copy only local broker settings into a private systemd environment file."""

import ipaddress
import sys
from pathlib import Path

from dotenv import dotenv_values


def quote(value):
    if not value or any(ch in value for ch in "\r\n\0"):
        raise ValueError("Missing or invalid local broker setting")
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


if __name__ == "__main__":
    address = ipaddress.IPv4Address(sys.argv[1])
    if not address.is_private or address.is_loopback or address.is_unspecified:
        raise SystemExit("Expected a private LAN address")
    env = dotenv_values(Path(sys.argv[2]), interpolate=False)
    config = {key: env.get(key) for key in ("MQTT_HOST", "MQTT_PORT", "MQTT_USERNAME", "MQTT_PASSWORD")}
    # The Pi service runs on the host, outside the Docker bridge.
    config["MQTT_HOST"] = "127.0.0.1"
    config["MQTT_PORT"] = config["MQTT_PORT"] or "1883"
    config["WEB_HOST"] = str(address)
    config["WEB_PORT"] = "8080"
    config["WEB_ORIGINS"] = f"http://{address}:8080,http://owennn-gateway.local:8080"
    with Path(sys.argv[3]).open("x") as target:
        target.writelines(f"{key}={quote(value)}\n" for key, value in config.items())
