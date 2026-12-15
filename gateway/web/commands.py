"""Manual and scheduled commands. All state changes run on the FastAPI event loop."""

from dataclasses import dataclass


class CommandError(Exception):
    pass


def validate(body):
    if not isinstance(body, dict) or set(body) != {"method", "params"}:
        raise CommandError("invalid")
    method, params = body["method"], body["params"]
    if not isinstance(params, dict):
        raise CommandError("invalid")
    if method == "setMode":
        if set(params) != {"mode"} or params["mode"] not in ("manual", "auto"):
            raise CommandError("invalid")
        return "mode", params["mode"]
    if method not in ("setFan", "setPump") or type(params.get("on")) is not bool:
        raise CommandError("invalid")
    if method == "setPump" and params["on"]:
        seconds = params.get("duration_s")
        if set(params) != {"on", "duration_s"} or type(seconds) is not int or not 1 <= seconds <= 300:
            raise CommandError("invalid")
    elif set(params) != {"on"}:
        raise CommandError("invalid")
    return ("fan" if method == "setFan" else "pump"), int(params["on"])


@dataclass
class Pending:
    target: int | str
    seq: int | None
    sent: float
    duration: int
    mismatch: bool = False
    automatic: bool = False


class Commands:
    def __init__(self, event):
        self.event = event
        self.pending = {}
        self.deadline = None
        self.uncertain = set()

    def reset(self):
        for name in self.pending:
            self.event("cancelled", name)
        self.pending.clear()
        self.uncertain.clear()
        self.deadline = None

    def expire(self, now):
        for name, cmd in list(self.pending.items()):
            if now - cmd.sent >= 5:
                del self.pending[name]
                self.event("unconfirmed", name)
                if cmd.target == 1:
                    self.uncertain.add(name)

    def send(self, body, publish, now, mqtt, status, data, confirmed, *, target_simulated=None):
        self.expire(now)
        name, target = validate(body)
        if not mqtt:
            raise CommandError("disconnected")
        stopping = target == 0
        automatic = target_simulated is not None
        if automatic:
            if name == "mode" or status != "online":
                raise CommandError("unavailable")
            if data.get("mode") != "auto":
                raise CommandError("manualSkip")
            if data.get("simulated") is not target_simulated:
                raise CommandError("wrongTarget")
            if stopping and (not data.get(name) or name in self.pending):
                raise CommandError("busy")
            body = {**body, "params": {**body["params"], "source": "rule"}}
        if not stopping:
            if status != "online" or data.get("mode") is None or data.get("simulated") is None:
                raise CommandError("unavailable")
            blocked = any(not automatic or not item.automatic or k == name
                          for k, item in self.pending.items())
            if blocked or self.uncertain:
                raise CommandError("busy")
            if data.get(name) == target:
                raise CommandError("unchanged")
            if name == "pump" and not data.get("tank_water_available"):
                raise CommandError("water_lock")
            if not automatic and name != "mode" and data["mode"] == "auto" and not confirmed:
                raise CommandError("confirm_auto")
            if name == "mode" and (data["pump"] or data["fan"]) and not confirmed:
                raise CommandError("confirm_mode")

        # No await between the interlock check, publish and reservation.
        if not publish(body):
            raise CommandError("disconnected")
        if stopping:
            self.pending.pop("mode", None)
            self.uncertain.discard(name)
        self.pending[name] = Pending(target, data.get("seq"), now, body["params"].get("duration_s", 0), automatic=automatic)
        self.event("sent", name, target)

    def observe(self, data, now):
        self.expire(now)
        self.uncertain.clear()
        if not data["pump"]:
            self.deadline = None
        for name, cmd in list(self.pending.items()):
            if cmd.seq is not None and data["seq"] <= cmd.seq:
                continue
            matched = data[name] == cmd.target
            if name != "mode":
                matched = matched and data["mode"] == ("auto" if cmd.automatic else "manual")
            if not matched:
                if not cmd.mismatch:
                    self.event("mismatch", name)
                cmd.mismatch = True
                continue
            del self.pending[name]
            if name == "pump" and cmd.target:
                self.deadline = cmd.sent + cmd.duration
            self.event("confirmed", name, cmd.target)

    def snapshot(self, now):
        self.expire(now)
        return {
            "pending": {
                k: {"target": v.target, "mismatch": v.mismatch} for k, v in self.pending.items()
            },
            "uncertain": sorted(self.uncertain),
            "remaining": None if self.deadline is None else max(0, self.deadline - now),
        }
