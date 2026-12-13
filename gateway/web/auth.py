import asyncio
import json
import os
import secrets
import time
from collections import deque
from dataclasses import dataclass

from argon2 import PasswordHasher
from argon2.exceptions import InvalidHashError, VerificationError

from .manage_users import ROLES, USERS


@dataclass
class Session:
    role: str
    csrf: str
    expires: float


class Auth:
    def __init__(self, path=USERS, clock=time.monotonic):
        if os.name != "nt" and path.stat().st_mode & 0o077:
            raise RuntimeError("users.json must be private (0600)")
        self.hashes = json.loads(path.read_text(encoding="utf-8"))
        if set(self.hashes) != set(ROLES) or not all(
            h.startswith("$argon2id$") for h in self.hashes.values()
        ):
            raise RuntimeError("Invalid account file")
        self.clock = clock
        self.hasher = PasswordHasher()
        self.sessions = {}
        self.attempts = {}
        self.limit = asyncio.Semaphore(2)

    def lookup(self, token):
        session = self.sessions.get(token)
        if session and self.clock() >= session.expires:
            del self.sessions[token]
            return None
        return session

    async def login(self, ip, name, password):
        name = name.strip().lower()
        key = (ip, name if name in ROLES else "unknown")
        async with self.limit:
            now = self.clock()
            self.attempts = {
                k: times for k, times in self.attempts.items() if times and times[-1] > now - 300
            }
            if key not in self.attempts and len(self.attempts) >= 1024:
                return 429
            times = self.attempts.setdefault(key, deque())
            while times and times[0] <= now - 300:
                times.popleft()
            if len(times) >= 5:
                return 429
            times.append(now)
            hashed = self.hashes.get(name, self.hashes["viewer"])
            try:
                await asyncio.to_thread(self.hasher.verify, hashed, password)
            except (VerificationError, InvalidHashError):
                return 401
            if name not in ROLES:
                return 401
            self.attempts.pop(key, None)
            self.sessions = {k: s for k, s in self.sessions.items() if s.expires > now}
            if len(self.sessions) >= 128:
                self.sessions.pop(next(iter(self.sessions)))
            token = secrets.token_urlsafe(32)
            self.sessions[token] = Session(name, secrets.token_urlsafe(32), now + 8 * 3600)
            return token
