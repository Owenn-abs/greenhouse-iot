"""Stage a dedicated release over the user's SSH connection. Requires a TTY."""

import re
import secrets
import subprocess
import sys
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

from .package import build


def deploy(host):
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9.@_-]*", host):
        raise SystemExit("Specify an SSH alias or user@hostname")
    name = "gh-u10-" + secrets.token_hex(6)
    options = ["-o", "StrictHostKeyChecking=yes", "-o", "ConnectTimeout=7"]
    with TemporaryDirectory() as tmp:
        archive = Path(tmp) / (name + ".tar.gz")
        build(archive)
        digest = sha256(archive.read_bytes()).hexdigest()
        subprocess.run(["scp", *options, str(archive), host + ":" + archive.name], check=True)
    # The server endpoint of this SSH session gives the current Pi LAN address.
    remote = f"""
        set -eu
        umask 077
        echo '{digest}  {name}.tar.gz' | sha256sum -c -
        mkdir {name}
        tar -xzf {name}.tar.gz -C {name}
        cd {name}
        echo "Staged at $PWD"
        bash web/prepare.sh
        pi_ip=$(echo "$SSH_CONNECTION" | cut -d ' ' -f 3)
        bash web/install.sh "$pi_ip"
    """
    subprocess.run(["ssh", *options, "-t", host, remote], check=True)


if __name__ == "__main__":
    try:
        deploy(sys.argv[1] if len(sys.argv) > 1 else "owennn-gateway")
    except subprocess.CalledProcessError as error:
        raise SystemExit(f"Deployment stopped at {error.cmd[0]} (exit {error.returncode}).") from None
