"""Local telemetry and observed transitions, independent of ThingsBoard storage."""

import csv
import io
import json
import sqlite3
import time
from contextlib import closing
from threading import Lock
from datetime import datetime, timezone, timedelta
from uuid import uuid4

DAY = 86400
WINDOWS = (1, 6, 24, 168, 720)
FIELDS = (
    "seq", "mode", "simulated", "pump", "fan", "temperature", "humidity",
    "zone3_temperature", "zone3_humidity", "light", "water_distance_cm",
    "water_level_valid", "water_level_pct", "tank_water_available", "tank_refill_needed",
    "soil_raw", "soil_in_air", "soil_valid", "soil_moisture", "modbus_errors",
)
LOCAL = timezone(timedelta(hours=7))


class Archive:
    def __init__(self, path):
        self.path = path
        self.active = {}
        self.pending = []
        self.pending_lock = Lock()
        self.retry_after = 0
        self.failed = False
        self.next_cleanup = 0
        self.revision = 0
        self.last_errors = None
        self.last_seq = None

    def connect(self):
        db = sqlite3.connect(self.path, timeout=1)
        db.row_factory = sqlite3.Row
        return db

    def initialize(self):
        with closing(self.connect()) as db, db:
            db.executescript("""
                PRAGMA journal_mode=WAL;
                CREATE TABLE IF NOT EXISTS samples (
                    stamp REAL, node TEXT, payload TEXT
                );
                CREATE INDEX IF NOT EXISTS samples_time ON samples(stamp);
                CREATE INDEX IF NOT EXISTS samples_node ON samples(node,stamp);
                CREATE TABLE IF NOT EXISTS incidents (
                    id TEXT PRIMARY KEY, kind TEXT, code TEXT, start REAL,
                    end REAL, result TEXT, detail TEXT
                );
                CREATE INDEX IF NOT EXISTS incident_time ON incidents(kind,start);
                UPDATE incidents SET result='interrupted' WHERE result='active';
            """)

    def enqueue(self, row):
        with self.pending_lock:
            self.pending.append(row)
            if self.failed and len(self.pending) > 2048:
                del self.pending[:-2048]

    def flush(self):
        # MQTT can keep appending while the worker writes the previous batch.
        if time.monotonic() < self.retry_after:
            return
        with self.pending_lock:
            batch, self.pending = self.pending, []
        cleanup = time.time() >= self.next_cleanup
        if not batch and not cleanup:
            return
        try:
            with closing(self.connect()) as db, db:
                db.execute("PRAGMA synchronous=NORMAL")
                db.executemany("INSERT INTO samples VALUES(?,?,?)", [r for r in batch if len(r) == 3])
                db.executemany("INSERT OR REPLACE INTO incidents VALUES(?,?,?,?,?,?,?)",
                               [r for r in batch if len(r) == 7])
                if cleanup:
                    cutoff = time.time() - 30 * DAY
                    db.execute("DELETE FROM samples WHERE stamp < ?", (cutoff,))
                    db.execute("DELETE FROM incidents WHERE start < ? AND result != 'active'", (cutoff,))
            if cleanup:
                self.next_cleanup = time.time() + 3600
            self.failed = False
        except sqlite3.Error:
            self.failed = True
            self.retry_after = time.monotonic() + 5
            with self.pending_lock:
                self.pending = (batch + self.pending)[-2048:]

    def notice(self, code, at, detail):
        self.enqueue((uuid4().hex, "alert", code, at, None, "notice", json.dumps(detail)))
        self.revision += 1

    def condition(self, code, present, at, detail=None):
        """None means observation ended. Only a valid new value can confirm recovery."""
        item = self.active.get(code)
        kind = "watering" if code == "pump" else "alert"
        if present and not item:
            item = (uuid4().hex, kind, code, at, None, "active", json.dumps(detail))
            self.active[code] = item
        elif not present and item:
            del self.active[code]
            item = (*item[:4], at if present is False else None,
                    "closed" if present is False else "interrupted", item[6])
        else:
            return
        self.enqueue(item)
        self.revision += 1

    def lost(self, key, at):
        for code in list(self.active):
            if code.startswith(key + "_") or (key == "a" and code == "pump"):
                self.condition(code, None, at)
        if key == "a":
            self.last_errors = self.last_seq = None

    def record(self, key, data, at):
        self.enqueue((at, key, json.dumps(data, separators=(",", ":"))))
        if key == "b":
            temp = data.get("temperature")
            self.condition("b_sensor", temp is None or data.get("humidity") is None, at)
            self.condition("b_heat", None if temp is None else temp > 32, at, temp)
            return

        if self.last_seq is not None and data["seq"] != self.last_seq + 1:
            self.lost("a", at)
        run = self.active.get("pump")
        if run and json.loads(run[6])["simulated"] != data["simulated"]:
            self.lost("a", at)
        self.condition("pump", bool(data["pump"]), at, {
            "mode": data["mode"], "simulated": data["simulated"],
            "known": self.last_seq is not None,
        })
        self.last_seq = data["seq"]
        valid = data["water_level_valid"]
        self.condition("a_water", not valid, at)
        self.condition("a_low", not data["tank_water_available"] if valid else None, at)
        self.condition("a_refill", data["tank_refill_needed"] if data["tank_water_available"] else None, at)
        self.condition("a_probe", not data["soil_valid"], at)
        soil = data.get("soil_moisture")
        self.condition("a_dry", None if soil is None else soil < 35, at, soil)
        self.condition("a_light", data["light"] is None, at)
        self.condition("a_sht", data["zone3_temperature"] is None or data["zone3_humidity"] is None, at)
        errors = data["modbus_errors"]
        if errors is not None and self.last_errors is not None:
            self.condition("a_errors", errors > self.last_errors, at)
        self.last_errors = errors

    def series(self, hours, end):
        start = end - hours * 3600
        result = {}
        # Seek the latest observation per bucket using the (node, stamp) index.
        # Each range has 3,600 buckets, from one second to twelve minutes wide.
        with closing(self.connect()) as db:
            for node in ("a", "b"):
                rows = db.execute("""
                    WITH RECURSIVE buckets(i) AS (
                        SELECT 1 UNION ALL SELECT i+1 FROM buckets WHERE i < 3600
                    )
                    SELECT s.stamp, s.payload FROM buckets
                    JOIN samples s ON s.rowid = (
                        SELECT rowid FROM samples
                        WHERE node=:node AND stamp > :start + (i-1)*:width
                          AND stamp <= :start + i*:width
                        ORDER BY stamp DESC, rowid DESC LIMIT 1
                    ) ORDER BY i
                """, {"node": node, "start": start, "width": hours})
                result[node] = [[at, json.loads(data)] for at, data in rows]
        return result

    def log(self, kind, hours, end):
        start = end - hours * 3600
        with closing(self.connect()) as db:
            rows = db.execute("""
                SELECT * FROM incidents WHERE kind=? AND (start>=? OR result='active')
                ORDER BY (result='active') DESC, start DESC LIMIT 100
            """, (kind, start))
            items = [dict(row, detail=json.loads(row["detail"])) for row in rows]
            summary = db.execute("""
                SELECT count(*) AS runs, sum(end-start) AS seconds, max(start) AS latest
                FROM incidents WHERE kind='watering' AND start>=? AND result='closed'
                  AND end>=start AND json_extract(detail,'$.known')=1
                  AND json_extract(detail,'$.simulated')=0
            """, (start,)).fetchone() if kind == "watering" else {}
        return {"items": items, "summary": dict(summary)}

    def export(self, hours, end):
        output = io.StringIO()
        writer = csv.writer(output)
        writer.writerow(["received_at_utc7", "node", *FIELDS])
        yield output.getvalue()
        # Release each read transaction between chunks, even with a slow client.
        with closing(self.connect()) as db:
            start = end - hours * 3600
            stamp, cursor = start, 0
            while True:
                rows = db.execute("""
                    SELECT stamp,rowid,node,payload FROM samples
                    WHERE (stamp,rowid) > (?,?) AND stamp > ? AND stamp <= ?
                    ORDER BY stamp,rowid LIMIT 512
                """, (stamp, cursor, start, end)).fetchall()
                if not rows:
                    return
                output.seek(0)
                output.truncate()
                for stamp, cursor, node, payload in rows:
                    data = json.loads(payload)
                    writer.writerow([datetime.fromtimestamp(stamp, LOCAL).isoformat(), node,
                                     *(data.get(k) for k in FIELDS)])
                yield output.getvalue()
