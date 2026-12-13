"""Observe new measurements on the Pi without sending any device commands."""

import asyncio
import os
import secrets
import sys
from pathlib import Path

from dotenv import dotenv_values

from .mqtt_client import LocalBroker
from .state import Store


class Observer(LocalBroker):
    def publish(self, body):
        raise RuntimeError("Read-only observer")


async def observe(path):
    env = dotenv_values(path, interpolate=False)
    for key in ("MQTT_USERNAME", "MQTT_PASSWORD"):
        os.environ[key] = env[key]
    os.environ["MQTT_HOST"] = "127.0.0.1"
    os.environ["MQTT_PORT"] = env.get("MQTT_PORT") or "1883"
    store = Store()
    observer = Observer(store, "gh-check-" + secrets.token_hex(5))
    observer.start()
    try:
        for _ in range(70):
            await asyncio.sleep(0.5)
            state = store.snapshot()
            if all(n["status"] == "online" for n in state["nodes"].values()):
                break
        print("MQTT:", "connected" if state["mqtt"] else "unavailable")
        for key, node in state["nodes"].items():
            print(
                f"Node {key.upper()}: {node['status']} ({len(store.nodes[key].history)} fresh samples)"
            )
        print("Only new telemetry counts. Repeat later for long publishing periods.")
    finally:
        observer.stop()


if __name__ == "__main__":
    asyncio.run(observe(Path(sys.argv[1])))
