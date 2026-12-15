"""Local schedules use Pi wall time for starts and monotonic time for durations."""

import asyncio
import json
from contextlib import closing
from dataclasses import dataclass
from datetime import date, datetime, time, timedelta
from typing import Literal
from uuid import uuid4

from pydantic import BaseModel, ConfigDict, Field, model_validator

from .archive import LOCAL
from .commands import CommandError


class Schedule(BaseModel):
    model_config = ConfigDict(extra="forbid", strict=True, str_strip_whitespace=True)
    name: str = Field(min_length=1, max_length=60)
    device: Literal["pump", "fan"]
    at: str = Field(pattern=r"^([01][0-9]|2[0-3]):[0-5][0-9]$")
    days: list[int] = Field(max_length=7)
    once: str | None = Field(default=None, pattern=r"^[0-9]{4}-[0-9]{2}-[0-9]{2}$")
    duration_s: int = Field(ge=1, le=86400)
    simulated: bool
    enabled: bool

    @model_validator(mode="after")
    def validate_schedule(self):
        if bool(self.days) == bool(self.once):
            raise ValueError("Select either weekdays or a date")
        if self.once:
            date.fromisoformat(self.once)
        if len(set(self.days)) != len(self.days) or not set(self.days) <= set(range(7)):
            raise ValueError("Invalid weekdays")
        if self.device == "pump" and self.duration_s > 300:
            raise ValueError("Pump duration exceeds 300 seconds")
        if self.device == "fan" and self.duration_s % 60:
            raise ValueError("Use whole minutes for the fan")
        return self

    def next_after(self, stamp):
        clock = time.fromisoformat(self.at)
        today = datetime.fromtimestamp(stamp, LOCAL).date()
        if self.once:
            target = datetime.combine(date.fromisoformat(self.once), clock, LOCAL).timestamp()
            return target if target > stamp else None
        for offset in range(8):
            day = today + timedelta(days=offset)
            target = datetime.combine(day, clock, LOCAL).timestamp()
            if day.weekday() in self.days and target > stamp:
                return target


@dataclass
class Run:
    seq: int
    start: float
    until: float
    phase: str = "starting"
    outcome: str = ""


class Scheduler:
    def __init__(self, store, archive, publish):
        self.store = store
        self.archive = archive
        self.publish = publish
        self.lock = asyncio.Lock()
        self.rows = {}
        self.runs = {}
        self.ready = False
        self.version = 0

    def initialize(self):
        with closing(self.archive.connect()) as db, db:
            db.execute("CREATE TABLE IF NOT EXISTS schedules (id TEXT PRIMARY KEY, body TEXT NOT NULL)")
            for key, body in db.execute("SELECT id, body FROM schedules"):
                row = json.loads(body)
                Schedule.model_validate(row["plan"])
                self.rows[key] = row
        self.ready = True
        for key, row in list(self.rows.items()):
            if row["result"] == "interrupted":
                self.notice(row, "lostRun")
                row["result"] = "lostRun"
                self.write(key, row)

    def snapshot(self):
        if not self.ready:
            return None
        return [
            {**row, "phase": self.runs[key].phase if key in self.runs else None}
            for key, row in sorted(self.rows.items(), key=lambda pair: pair[1]["next"] or float("inf"))
        ]

    def write(self, key, row):
        with closing(self.archive.connect()) as db, db:
            if row is None:
                db.execute("DELETE FROM schedules WHERE id=?", (key,))
            else:
                db.execute("INSERT OR REPLACE INTO schedules VALUES(?,?)", (key, json.dumps(row)))

    async def save(self, key, row):
        await asyncio.to_thread(self.write, key, row)
        if row is None:
            del self.rows[key]
        else:
            self.rows[key] = row
        self.version += 1

    async def change(self, key, version, spec):
        async with self.lock:
            if not self.ready or self.archive.failed:
                raise CommandError("storage")
            old = self.rows.get(key)
            if key and (not old or old["version"] != version):
                raise CommandError("scheduleChanged")
            if key in self.runs:
                raise CommandError("scheduleBusy")
            if spec is None:
                await self.save(key, None)
                return
            key = key or uuid4().hex
            last = old["last"] if old else None
            after = max(self.store.wall(), last or 0)
            due = spec.next_after(after) if spec.enabled else None
            if spec.enabled and due is None:
                raise CommandError("pastDate")
            await self.save(key, {
                "id": key, "version": version + 1, "plan": spec.model_dump(),
                "next": due, "last": last, "result": old["result"] if old else None,
            })

    def notice(self, row, reason):
        if row["plan"]["device"] == "fan" and reason in ("unconfirmed", "lostRun", "overrideRun"):
            node = self.store.nodes["a"]
            if node.status(self.store.clock()) != "online" or node.data.get("fan") != 0:
                self.archive.condition("checkFan", True, self.store.wall())
        self.archive.notice("scheduleAlert", self.store.wall(), {
            "name": row["plan"]["name"], "device": row["plan"]["device"], "reason": reason,
        })

    def lost(self):
        for run in self.runs.values():
            if not run.outcome:
                run.outcome = "lostRun"

    def observe(self, data):
        if not data["fan"]:
            self.archive.condition("checkFan", False, self.store.wall())
        # An observed state is not an RPC acknowledgement or proof of water flow.
        for key, run in self.runs.items():
            if run.outcome or data["seq"] <= run.seq:
                continue
            plan = self.rows[key]["plan"]
            device = plan["device"]
            if data["mode"] != "auto" or data["simulated"] != plan["simulated"]:
                run.outcome = "overrideRun"
            elif run.phase in ("starting", "unconfirmed"):
                if data[device]:
                    run.phase = "running"
                    self.version += 1
                elif run.phase == "unconfirmed":
                    run.outcome = "unconfirmed"
            elif not data[device]:
                early = self.store.clock() < run.until - 0.5
                run.outcome = "earlyStop" if early else "scheduleDone"

    async def finish(self, key, reason):
        row = self.rows[key]
        await self.save(key, {**row, "result": reason, "version": row["version"] + 1})
        self.runs.pop(key, None)
        if reason != "scheduleDone":
            self.notice(row, reason)

    def command(self, spec, on):
        node = self.store.nodes["a"]
        params = {"on": on}
        if spec.device == "pump" and on:
            params["duration_s"] = spec.duration_s
        body = {"method": "setPump" if spec.device == "pump" else "setFan", "params": params}
        self.store.commands.send(
            body, self.publish, self.store.clock(), self.store.mqtt, node.status(self.store.clock()),
            node.data, False, target_simulated=spec.simulated,
        )

    async def start(self, key, startup):
        row = self.rows[key]
        spec = Schedule.model_validate(row["plan"])
        due = row["next"]
        following = spec.next_after(max(due, self.store.wall()))
        # Commit the occurrence before publishing. A restart cannot replay a start.
        await self.save(key, {
            **row, "last": due, "next": following, "result": "interrupted",
            "plan": {**row["plan"], "enabled": following is not None},
            "version": row["version"] + 1,
        })
        if startup or not 0 <= self.store.wall() - due < 5:
            await self.finish(key, "missedRun")
            return
        if self.archive.failed:
            await self.finish(key, "storage")
            return
        if any(self.rows[k]["plan"]["device"] == spec.device for k in self.runs):
            await self.finish(key, "overlap")
            return
        try:
            self.command(spec, True)
        except CommandError as exc:
            await self.finish(key, str(exc))
            return
        now = self.store.clock()
        self.runs[key] = Run(self.store.nodes["a"].data["seq"], now, now + spec.duration_s)

    async def advance(self, key, run):
        now = self.store.clock()
        spec = Schedule.model_validate(self.rows[key]["plan"])
        if run.outcome:
            await self.finish(key, run.outcome)
        elif run.phase == "starting" and now - run.start >= 5:
            if spec.device == "fan":
                # Keep the stop timer if the first ON report was delayed.
                run.phase = "unconfirmed"
                self.version += 1
            else:
                await self.finish(key, "unconfirmed")
        elif run.phase == "running" and spec.device == "fan" and now >= run.until:
            # Never issue a delayed stop against a new manual session.
            try:
                self.command(spec, False)
                run.phase = "stopping"
                self.version += 1
            except CommandError:
                await self.finish(key, "lostRun")
        elif now >= run.until + 5:
            await self.finish(key, "unconfirmed")

    async def tick(self, startup=False):
        if not self.ready:
            return
        async with self.lock:
            for key, run in list(self.runs.items()):
                await self.advance(key, run)
            for key, row in list(self.rows.items()):
                if key not in self.runs and row["next"] is not None and row["next"] <= self.store.wall():
                    await self.start(key, startup)
