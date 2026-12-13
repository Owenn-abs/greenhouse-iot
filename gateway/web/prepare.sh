#!/bin/bash
# Unprivileged, independent of the existing gateway virtual environment.
set -euo pipefail
cd "$(dirname "$0")/.."
umask 077
python3 -m venv .venv
.venv/bin/python -m pip install --disable-pip-version-check --only-binary=:all: -q -r requirements.txt
.venv/bin/python -B -c 'from web.main import create_app; import uvicorn, websockets; print("U10 dependencies ready")'
