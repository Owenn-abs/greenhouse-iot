"""Run interactively on the gateway. Never pass passwords on the command line."""

import getpass
import json
import os
import tempfile
from pathlib import Path

from argon2 import PasswordHasher

USERS = Path("/etc/gh-web/users.json")
ROLES = ("viewer", "operator")


def main():
    import pwd

    account = pwd.getpwnam("gh-web")
    hasher = PasswordHasher()
    hashes = {}
    for name in ROLES:
        password = getpass.getpass(f"{name} password (12+ characters): ")
        if not 12 <= len(password) <= 256 or password != getpass.getpass("Repeat password: "):
            raise SystemExit("Use 12–256 characters and matching entries. Nothing saved.")
        if "viewer" in hashes:
            from argon2.exceptions import VerifyMismatchError

            try:
                hasher.verify(hashes["viewer"], password)
            except VerifyMismatchError:
                pass
            else:
                raise SystemExit("Use different passwords for the two roles.")
        hashes[name] = hasher.hash(password)
    with tempfile.NamedTemporaryFile(mode="w", dir=USERS.parent, delete=False) as f:
        os.fchmod(f.fileno(), 0o600)
        json.dump(hashes, f)
        f.flush()
        os.fchown(f.fileno(), account.pw_uid, account.pw_gid)
    os.replace(f.name, USERS)
    print("Accounts saved. Restart gh-web to invalidate existing sessions.")


if __name__ == "__main__":
    main()
