"""Read local gateway health. Runs separately, never exposes logs to browsers."""

from contextlib import suppress
import json
import os
import re
import sqlite3
import shutil
import subprocess
import sys
import tempfile
import time
from datetime import UTC, datetime
from pathlib import Path

OUTPUT = Path("/run/gh-gateway-monitor/status.json")
LOG_TIME = "%Y-%m-%d %H:%M:%S.%f"
FRESH = 90


def docker(*args):
    return subprocess.run(
        ["/usr/bin/docker", *args],
        check=True,
        text=True,
        errors="replace",
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=3,
    ).stdout


def storage_dir():
    volume = docker("volume", "inspect", "--format", "{{.Mountpoint}}", "tb-gw-data").strip()
    if not volume.startswith("/"):
        raise ValueError("Cannot resolve volume")
    return Path(volume)


def count_rows(folder):
    """A fallback count of persisted rows only, not the in-process write queue."""
    files = sorted(folder.glob("*.db"))
    if not files:
        raise FileNotFoundError("No gateway databases")
    total = 0
    for path in files:
        if path.is_symlink() or not path.is_file():
            raise ValueError("Unexpected database path")
        wal, shm = Path(str(path) + "-wal"), Path(str(path) + "-shm")
        if wal.exists() and not (os.access(wal, os.R_OK) and os.access(shm, os.R_OK)):
            raise OSError("WAL sidecars unreadable")
        db = sqlite3.connect(path.as_uri() + "?mode=ro", uri=True, timeout=0.2)
        try:
            db.execute("PRAGMA query_only=ON")
            table = db.execute(
                "SELECT 1 FROM sqlite_master WHERE type='table' AND name='messages'"
            ).fetchone()
            if not table:
                raise ValueError("Unexpected gateway database schema")
            total += db.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
        finally:
            db.close()
    if files != sorted(folder.glob("*.db")):
        raise OSError("Database rotation during read")
    return total


def unknown(now):
    return {"at": now, "cloud": "unknown", "queue": None, "source": None, "measured": None}


def parse_logs(logs, now, started):
    result = unknown(now)
    for line in logs.splitlines():
        try:
            at = datetime.strptime(line[:23], LOG_TIME).replace(tzinfo=UTC).timestamp()
        except ValueError:
            continue
        if at < started or at > now + 2:
            continue
        if "MQTT client was disconnected" in line or "Waiting for connection to be established" in line:
            result["cloud"] = "offline"
        elif "MQTT client connected to platform" in line:
            result["cloud"] = "online"
        elif "Collected regular statistics" in line:
            count = re.search(r"""['"]storageMsgCount['"]:\s*(\d+)""", line)
            if count and now - at <= FRESH:
                result.update(queue=int(count[1]), source="stats", measured=at)
                if result["cloud"] == "unknown" and re.search(
                    r"""['"]platformMsgPushed['"]:\s*[1-9]""", line
                ):
                    result["cloud"] = "online"
    return result


def snapshot():
    info = docker("inspect", "--format", "{{.State.Running}} {{.State.StartedAt}}", "tb-gateway")
    running, since = info.split()
    if running != "true":
        return dict(unknown(time.time()), cloud="offline")
    started = datetime.fromisoformat(since).timestamp()
    logs = docker("logs", "--since", "10m", "--tail", "500", "tb-gateway")
    now = time.time()
    status = parse_logs(logs, now, started)
    if status["cloud"] == "offline" or status["queue"] is None:
        try:
            status.update(queue=count_rows(storage_dir()), source="sqlite", measured=now)
        except (ValueError, sqlite3.Error, OSError, subprocess.SubprocessError):
            # Keep only a fresh, timestamped measurement if the fallback is unavailable.
            pass
    return status


def write_status(report, path=OUTPUT):
    with tempfile.NamedTemporaryFile("w", dir=path.parent, delete=False) as f:
        json.dump(report, f)
        os.chmod(f.name, 0o644)
    os.replace(f.name, path)


class PiHealth:
    def __init__(self):
        self.previous = None

    def read(self):
        host = {}
        with suppress(OSError, ValueError, IndexError):
            host["uptime"] = int(float(Path("/proc/uptime").read_text().split()[0]))
        with suppress(OSError, ValueError):
            host["temperature"] = float(Path("/sys/class/thermal/thermal_zone0/temp").read_text()) / 1000
        with suppress(OSError, ValueError, ZeroDivisionError, KeyError, IndexError):
            mem = dict((line.split(":")[0], int(line.split()[1]))
                       for line in Path("/proc/meminfo").read_text().splitlines()
                       if line.startswith(("MemAvailable:", "MemTotal:")))
            host["ram"] = round(100 * (1 - mem["MemAvailable"] / mem["MemTotal"]), 1)
        with suppress(OSError, ValueError, ZeroDivisionError):
            disk = shutil.disk_usage("/")
            host["disk"] = round(100 * disk.used / disk.total, 1)
            host["free"] = round(disk.free / 2**30, 1)
        with suppress(OSError, ValueError, ZeroDivisionError, IndexError):
            ticks = [int(x) for x in Path("/proc/stat").read_text().splitlines()[0].split()[1:9]]
            total, idle = sum(ticks), sum(ticks[3:5])
            old, self.previous = self.previous, (total, idle)
            if old:
                host["cpu"] = round(100 * (1 - (idle - old[1]) / (total - old[0])), 1)
        services = {}
        with suppress(OSError, subprocess.SubprocessError):
            names = ["mosquitto", "gh-lwt-adapter", "gh-web", "gh-gateway-monitor"]
            states = subprocess.run(
                ["/usr/bin/systemctl", "is-active", *names], capture_output=True,
                text=True, timeout=2,
            ).stdout.splitlines()
            if len(states) == len(names):
                services.update(zip(names, states))
        with suppress(OSError, subprocess.SubprocessError):
            services["tb-gateway"] = docker("inspect", "--format", "{{.State.Status}}", "tb-gateway").strip()
        host["services"] = services
        return host


def main():
    if "--check" in sys.argv:
        print("Verified messages schema. Persisted rows:", count_rows(storage_dir()))
        return
    pi = PiHealth()
    while True:
        start = time.monotonic()
        try:
            report = snapshot()
        except (ValueError, OSError, subprocess.SubprocessError):
            report = unknown(time.time())
        report["host"] = pi.read()
        write_status(report)
        time.sleep(max(0.5, 5 - (time.monotonic() - start)))


if __name__ == "__main__":
    main()
