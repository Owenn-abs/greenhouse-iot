
import json
import os
from pathlib import Path

import paho.mqtt.client as mqtt
from dotenv import load_dotenv

load_dotenv(Path(__file__).resolve().parents[1] / ".env")

STATUS_TOPICS = {
    "gh/node-a/status": "gh-node-a",
    "tele/gh-node-b/LWT": "gh-node-b",
}


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code != 0:
        print(f"MQTT connection failed: {reason_code}", flush=True)
        return

    print("LWT adapter connected to Mosquitto", flush=True)

    for topic in STATUS_TOPICS:
        client.subscribe(topic, qos=1)


def on_message(client, userdata, message):
    device = STATUS_TOPICS.get(message.topic)
    status = message.payload.decode("utf-8", errors="replace").strip().lower()

    if device is None or status not in ("online", "offline"):
        return

    topic = f"gh/gateway/status/{device}/{status}"
    payload = json.dumps({"deviceName": device})

    client.publish(topic, payload, qos=1, retain=False)

    print(f"{device}: {status} -> {topic}", flush=True)


client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2,
    client_id="gh-lwt-adapter"
)

client.username_pw_set(
    os.environ["MQTT_USERNAME"],
    os.environ["MQTT_PASSWORD"]
)

client.on_connect = on_connect
client.on_message = on_message

client.connect_async(
    os.getenv("MQTT_HOST", "localhost"),
    int(os.getenv("MQTT_PORT", "1883")),
    keepalive=60
)

client.loop_forever(retry_first_connection=True)
