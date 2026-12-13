"""Build a deployable, explicit allowlist without firmware, secrets or test data."""

import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = [
    "requirements.txt",
    "systemd/gh-gateway-monitor.service",
    "systemd/gh-web.service",
    "web/__init__.py",
    "web/auth.py",
    "web/commands.py",
    "web/gateway_monitor.py",
    "web/main.py",
    "web/manage_users.py",
    "web/mqtt_client.py",
    "web/state.py",
    "web/install.sh",
    "web/prepare.sh",
    "web/configure.py",
    "web/check.py",
    "web/README.md",
    "web/static/index.html",
    "web/static/mark.svg",
    "web/static/css/main.css",
    "web/static/js/app.js",
    "web/static/js/chart.js",
    "web/static/js/ui.js",
    "web/static/vendor/Inter-LICENSE",
    "web/static/vendor/LICENSE",
    "web/static/vendor/inter-latin-wght-normal.woff2",
    "web/static/vendor/inter-vietnamese-wght-normal.woff2",
    "web/static/vendor/uPlot.min.css",
    "web/static/vendor/uPlot.iife.min.js",
]


def build(output):
    import io

    with tarfile.open(output, "x:gz") as archive:
        for name in FILES:
            data = (ROOT / name).read_bytes()
            if not name.endswith(".woff2"):
                data = data.replace(b"\r\n", b"\n")
            info = tarfile.TarInfo(name)
            info.size = len(data)
            archive.addfile(info, io.BytesIO(data))


if __name__ == "__main__":
    build(sys.argv[1])
