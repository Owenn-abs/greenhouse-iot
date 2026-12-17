"""The MQTT thread hands messages to the single application loop."""

import asyncio
import json
import os

import paho.mqtt.client as mqtt

from .state import TOPICS


class LocalBroker:
    def __init__(self, store, client_id="gh-local-web"):
        self.store = store
        self.client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id=client_id,
            clean_session=True,
            protocol=mqtt.MQTTv311,
        )
        self.client.on_connect = self.on_connect
        self.client.on_disconnect = self.on_disconnect
        self.client.on_message = self.on_message

    def start(self):
        self.loop = asyncio.get_running_loop()
        self.client.username_pw_set(os.environ["MQTT_USERNAME"], os.environ["MQTT_PASSWORD"])
        self.client.reconnect_delay_set(1, 15)
        self.client.connect_async(
            os.getenv("MQTT_HOST", "localhost"), int(os.getenv("MQTT_PORT", "1883")), 20
        )
        self.client.loop_start()

    def stop(self):
        self.client.disconnect()
        self.client.loop_stop()

    def on_connect(self, client, userdata, flags, code, properties):
        if not code.is_failure:
            client.subscribe([(topic, 1) for topic in TOPICS])
            self.loop.call_soon_threadsafe(self.store.broker, True)

    def on_disconnect(self, client, userdata, flags, code, properties):
        self.loop.call_soon_threadsafe(self.store.broker, False)

    def on_message(self, client, userdata, message):
        self.loop.call_soon_threadsafe(
            self.store.receive, message.topic, message.payload, message.retain
        )

    def publish(self, body):
        if not self.client.is_connected():
            return False
        receipt = self.client.publish(
            "gh/node-a/cmd", json.dumps(body, separators=(",", ":")), qos=0, retain=False
        )
        return receipt.rc == mqtt.MQTT_ERR_SUCCESS
