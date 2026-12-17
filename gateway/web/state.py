"""Normalize raw messages and age them by local receipt time."""

import ipaddress
import json
import math
import time
from collections import deque
from statistics import median

from .commands import Commands

# Same ADC references as firmware/node-a/include/config.h.
SOIL_DRY_ADC = 2800
SOIL_WET_ADC = 2000
SOIL_WET_MIN_ADC = 1900
SOIL_AIR_ADC = 3500

TOPICS = {
    "gh/node-a/telemetry": ("a", "sample"),
    "gh/node-a/status": ("a", "lwt"),
    "gh/node-a/info": ("a", "info"),
    "gh/node-a/attributes": ("a", "period"),
    "tele/gh-node-b/SENSOR": ("b", "sample"),
    "tele/gh-node-b/LWT": ("b", "lwt"),
    "stat/gh-node-b/RESULT": ("b", "period"),
}


def reject_nonfinite(value):
    raise ValueError("Non-finite JSON number")


def number(value, lo, hi):
    if type(value) in (int, float) and lo <= value <= hi and math.isfinite(value):
        return value


def integer(value, lo, hi):
    if type(value) is int and lo <= value <= hi:
        return value


def normalize_a(raw):
    data = {key: integer(raw.get(key), 0, 1) for key in ("pump", "fan")}
    data["seq"] = integer(raw.get("seq"), 0, 2**32 - 1)
    data["mode"] = raw.get("mode")
    if None in data.values() or data["mode"] not in ("auto", "manual"):
        return None
    if type(raw.get("simulated")) is not bool:
        return None
    data["simulated"] = raw["simulated"]
    data["light"] = number(raw.get("light"), 0, 65535)
    data["zone3_temperature"] = number(raw.get("zone3_temperature"), -40, 125)
    data["zone3_humidity"] = number(raw.get("zone3_humidity"), 0, 100)
    data["modbus_errors"] = integer(raw.get("modbus_errors"), 0, 2**32 - 1)
    data["soil_raw"] = integer(raw.get("soil_raw"), 0, 4095)
    data["soil_in_air"] = raw.get("soil_in_air") is True or (data["soil_raw"] or 0) >= SOIL_AIR_ADC
    if raw.get("soil_valid") is True and data["soil_raw"] is not None and not data["soil_in_air"]:
        data["soil_moisture"] = number(raw.get("soil_moisture"), 0, 100)
    data["soil_valid"] = data.get("soil_moisture") is not None

    data["water_distance_cm"] = number(raw.get("water_distance_cm"), 0, 1000)
    level = number(raw.get("water_level_pct"), 0, 100)
    valid = raw.get("water_level_valid") is True and level is not None
    data["water_level_valid"] = valid
    data["water_level_pct"] = level if valid else None
    data["tank_water_available"] = valid and level >= 20 and raw.get("tank_water_available") is True
    data["tank_refill_needed"] = valid and raw.get("tank_refill_needed") is True
    return data


def normalize_b(raw):
    dht = raw.get("DHT20")
    adc = raw.get("ANALOG")
    soil = integer(adc.get("A1"), 0, 4095) if isinstance(adc, dict) else None
    if not isinstance(dht, dict):
        dht = {}
    data = {
        "temperature": number(dht.get("Temperature"), -40, 85)
        if raw.get("TempUnit", "C") == "C"
        else None,
        "humidity": number(dht.get("Humidity"), 0, 100),
        "soil_raw": soil,
        "soil_in_air": soil >= SOIL_AIR_ADC if soil is not None else None,
        "soil_valid": SOIL_WET_MIN_ADC <= soil <= SOIL_DRY_ADC if soil is not None else None,
    }
    if data["soil_valid"]:
        data["soil_moisture"] = min(100, 100 * (SOIL_DRY_ADC - soil) / (SOIL_DRY_ADC - SOIL_WET_ADC))
    # Explicit sensor failures must clear previous readings immediately.
    if isinstance(raw.get("DHT20"), dict) or isinstance(adc, dict):
        return data


class Node:
    def __init__(self, name):
        self.name = name
        self.ip = None
        self.data = {}
        self.last = None
        self.timestamp = None
        self.lwt = None
        self.fresh_connection = False
        self.period = 10
        self.requested = None
        self.period_ack = False
        self.gaps = deque(maxlen=3)
        self.history = deque(maxlen=3600)
        self.previous_status = "unknown"

    def status(self, now):
        if self.lwt == "offline":
            return "offline"
        if self.last is None or not self.fresh_connection:
            return "unknown"
        return "stale" if now - self.last >= max(30, self.period * 3) else "online"

    def set_period(self, value):
        if self.name == "b":
            if integer(value.get("TelePeriod"), 10, 3600):
                self.period = value["TelePeriod"]
                self.period_ack = True
            return
        if not integer(value.get("tele_period_s"), 1, 3600):
            return
        if set(value) - {"tele_period_s", "soil_min", "soil_max", "temp_max"}:
            return
        for field in ("soil_min", "soil_max", "temp_max"):
            limits = (-40, 85) if field == "temp_max" else (0, 100)
            if field in value and number(value[field], *limits) is None:
                return
        if value.get("soil_min", 0) >= value.get("soil_max", 100):
            return
        self.requested = value["tele_period_s"]
        self.gaps.clear()

    def record(self, data, now, stamp, skip_gap):
        # Require consistent intervals. A retained partial update is not an ACK.
        if skip_gap or not self.fresh_connection:
            self.gaps.clear()
        elif not self.period_ack and self.last is not None:
            gap = now - self.last
            minimum = 0.8 if self.name == "a" else 9.5
            if minimum <= gap <= 3601:
                self.gaps.append(gap)
                if len(self.gaps) == 3:
                    mid = median(self.gaps)
                    if max(self.gaps) - min(self.gaps) <= max(0.5, mid * 0.12):
                        self.period = min(3600, round(mid))
        self.data = data
        self.last, self.timestamp = now, stamp
        self.fresh_connection = True
        self.history.append((now, stamp, data))
        self.prune(now)

    def prune(self, now):
        while self.history and now - self.history[0][0] >= 3600:
            self.history.popleft()

    def snapshot(self, now):
        return {
            "status": self.status(now),
            "period": self.period,
            "ip": self.ip,
            "requested": self.requested,
            "age": None if self.last is None else max(0, now - self.last),
            "at": self.timestamp,
            "data": self.data,
        }


class Store:
    def __init__(self, clock=time.monotonic, wall=time.time):
        self.clock, self.wall = clock, wall
        self.nodes = {key: Node(key) for key in ("a", "b")}
        self.mqtt = False
        self.events = deque(maxlen=100)
        self.commands = Commands(self.event)
        self.version = 0
        self.cloud = "unknown"
        self.archive = None
        self.scheduler = None

    def event(self, kind, item="", value=None):
        self.events.appendleft({"at": self.wall(), "kind": kind, "item": item, "value": value})
        self.version += 1

    def broker(self, connected):
        if connected == self.mqtt:
            return
        self.mqtt = connected
        if self.scheduler:
            self.scheduler.lost()
        if self.archive:
            self.archive.condition("mqttDown", not connected, self.wall())
            for key in self.nodes:
                self.archive.lost(key, self.wall())
                self.archive.condition("offline" + key, None, self.wall())
        for node in self.nodes.values():
            node.fresh_connection = False
            node.lwt = None
            node.previous_status = "unknown"
        self.commands.reset()
        self.event("broker", value=connected)

    def receive(self, topic, payload, retained=False):
        if not self.mqtt or topic not in TOPICS or len(payload) > 16384:
            return
        key, kind = TOPICS[topic]
        node = self.nodes[key]
        if kind == "lwt":
            status = payload.decode("ascii", errors="replace").strip().lower()
            if status in ("online", "offline"):
                if status == "offline" or node.lwt == "offline":
                    node.fresh_connection = False
                    if key == "a":
                        self.commands.reset()
                node.lwt = status
                self.tick()
            return
        if retained and kind == "sample":
            return
        try:
            raw = json.loads(payload, parse_constant=reject_nonfinite)
        except (ValueError, RecursionError):
            return
        if not isinstance(raw, dict):
            return
        if kind == "period":
            node.set_period(raw)
            self.version += 1
            return
        if kind == "info":
            try:
                node.ip = str(ipaddress.IPv4Address(str(raw.get("ip"))))
            except ValueError:
                node.ip = None
            self.version += 1
            # A new non-retained info event is emitted on MQTT reconnect.
            if not retained:
                node.fresh_connection = False
                self.commands.reset()
                self.tick()
            return

        data = normalize_a(raw) if key == "a" else normalize_b(raw)
        if not data:
            return
        now = self.clock()
        if node.status(now) != "online":
            if self.archive:
                self.archive.lost(key, self.wall())
            if key == "a" and self.scheduler:
                self.scheduler.lost()
        previous = node.data
        skip_gap = False
        if key == "a":
            if previous and node.fresh_connection:
                if data["seq"] == previous["seq"]:
                    return
                if data["seq"] < previous["seq"]:
                    self.commands.reset()
                    if self.scheduler:
                        self.scheduler.lost()
                    self.event("restart", key)
                    skip_gap = True
                else:
                    for field in ("pump", "fan", "mode"):
                        if previous[field] != data[field]:
                            self.event("change", field, data[field])
                            skip_gap = True
            skip_gap = skip_gap or bool(self.commands.pending)
            self.commands.observe(data, now)
            if self.scheduler and node.lwt != "offline":
                self.scheduler.observe(data)
        node.record(data, now, self.wall(), skip_gap)
        if self.archive and node.status(now) == "online":
            self.archive.record(key, data, node.timestamp)
        self.tick()
        self.version += 1

    def tick(self):
        now = self.clock()
        self.commands.expire(now)
        for key, node in self.nodes.items():
            node.prune(now)
            status = node.status(now)
            if status != node.previous_status:
                if self.archive:
                    if status != "online":
                        self.archive.lost(key, self.wall())
                    self.archive.condition("offline" + key, status != "online" if status != "unknown" else None, self.wall(), status)
                node.previous_status = status
                self.event("node", key, status)
                if key == "a" and status != "online":
                    self.commands.reset()
                    if self.scheduler:
                        self.scheduler.lost()

    def send(self, body, publish, confirmed=False):
        self.tick()
        node = self.nodes["a"]
        now = self.clock()
        self.commands.send(body, publish, now, self.mqtt, node.status(now), node.data, confirmed)

    def snapshot(self):
        self.tick()
        now = self.clock()
        return {
            "mqtt": self.mqtt,
            "nodes": {k: n.snapshot(now) for k, n in self.nodes.items()},
            **self.commands.snapshot(now),
            "at": self.wall(),
            "version": self.version,
        }

    def history(self):
        self.tick()
        return {k: [[at, data] for _, at, data in n.history] for k, n in self.nodes.items()}
