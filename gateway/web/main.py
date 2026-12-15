"""One ASGI process owns MQTT, sessions and bounded histories."""

import asyncio
import json
import os
import sqlite3
import time
from contextlib import asynccontextmanager, suppress
from pathlib import Path

from fastapi import FastAPI, HTTPException, Request, WebSocket, WebSocketDisconnect
from fastapi.responses import FileResponse, JSONResponse, StreamingResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, ConfigDict, Field

from .archive import Archive, WINDOWS
from .auth import Auth
from .commands import CommandError
from .manage_users import USERS
from .mqtt_client import LocalBroker
from .state import Store
from .schedules import Schedule, Scheduler

STATIC = Path(__file__).parent / "static"
STATUS = Path("/run/gh-gateway-monitor/status.json")
COOKIE = "gh_session"


class Login(BaseModel):
    model_config = ConfigDict(extra="forbid")
    username: str = Field(max_length=40)
    password: str = Field(max_length=256)


def read_health(path):
    try:
        report = json.loads(path.read_text())
        if 0 <= time.time() - report["at"] < 16:
            return {**{k: report[k] for k in ("cloud", "queue", "source", "measured")},
                    "host": report.get("host"), "at": report["at"]}
    except (OSError, KeyError, TypeError, ValueError):
        pass
    return {"cloud": "unknown", "queue": None, "source": None, "measured": None}


def create_app(users=USERS, monitor=STATUS, broker_factory=LocalBroker, store=None, origins=None, database=None):
    store = store or Store()
    if database is None:
        folder = Path("/var/lib/gh-web") if monitor == STATUS else monitor.parent
        database = folder / "greenhouse.db"
    archive = Archive(database)
    flush_lock = asyncio.Lock()
    stopping = asyncio.Event()

    async def flush():
        async with flush_lock:
            if store.archive:
                await asyncio.to_thread(archive.flush)

    auth = Auth(users)
    broker = broker_factory(store)
    scheduler = Scheduler(store, archive, broker.publish)
    origins = origins or {
        url.strip().rstrip("/")
        for url in os.getenv("WEB_ORIGINS", "http://localhost:8080,http://127.0.0.1:8080").split(",")
    }
    health = read_health(monitor)
    listeners = set()

    def snapshot():
        return {
            **store.snapshot(), "gateway": health,
            "alerts": [k for k in archive.active if k != "pump"],
            "revision": archive.revision,
            "schedules": scheduler.snapshot(),
            "storage": store.archive is not None and not archive.failed,
        }

    async def tick():
        nonlocal health
        previous = None
        started = time.monotonic()
        while not stopping.is_set():
            if store.archive and not store.mqtt and time.monotonic() - started >= 5:
                archive.condition("mqttDown", True, store.wall())
            health = read_health(monitor)
            if store.cloud != health["cloud"]:
                store.cloud = health["cloud"]
                store.event("cloud", value=store.cloud)
                archive.condition("cloudDown", store.cloud == "offline" if store.cloud != "unknown" else None, store.wall())
            store.tick()
            try:
                await scheduler.tick()
            except sqlite3.Error:
                archive.failed = True
            if store.archive and (archive.pending or time.time() >= archive.next_cleanup):
                await flush()
            current = (store.version, health, archive.revision, archive.failed, scheduler.version)
            if previous != current:
                previous = current
                for signal in listeners:
                    signal.set()
            with suppress(TimeoutError):
                await asyncio.wait_for(stopping.wait(), 0.25)

    @asynccontextmanager
    async def lifespan(app):
        try:
            archive.initialize()
            store.archive = archive
            # A preview or test store may already have a bounded set of samples.
            for key, node in store.nodes.items():
                for _, at, data in node.history:
                    archive.record(key, data, at)
        except sqlite3.Error:
            archive.failed = True
        if store.archive:
            try:
                scheduler.initialize()
                store.scheduler = scheduler
                await scheduler.tick(startup=True)
            except (sqlite3.Error, ValueError, KeyError, TypeError):
                scheduler.ready = False
        broker.start()
        timer = asyncio.create_task(tick())
        try:
            yield
        finally:
            broker.stop()
            stopping.set()
            await timer
            await flush()

    app = FastAPI(lifespan=lifespan, docs_url=None, redoc_url=None, openapi_url=None)
    app.state.auth, app.state.store, app.state.broker = auth, store, broker

    def allowed(headers, check_origin=True):
        origin = "http://" + headers.get("host", "").lower()
        return origin in origins and (not check_origin or headers.get("origin") == origin)

    @app.middleware("http")
    async def secure(request, call_next):
        post = request.method not in ("GET", "HEAD")
        if not allowed(request.headers, post):
            return JSONResponse({"detail": "origin"}, 403)
        if request.url.path.startswith("/api/") and request.url.path != "/api/login":
            session = auth.lookup(request.cookies.get(COOKIE))
            if not session:
                return JSONResponse({"detail": "login"}, 401)
            if post and request.headers.get("x-csrf-token") != session.csrf:
                return JSONResponse({"detail": "csrf"}, 403)
            request.state.session = session
        response = await call_next(request)
        response.headers["Cache-Control"] = "no-store"
        response.headers["X-Content-Type-Options"] = "nosniff"
        response.headers["Content-Security-Policy"] = (
            "default-src 'self'; style-src 'self' 'unsafe-inline'; "
            "connect-src 'self' ws://" + request.headers["host"] + "; object-src 'none'; "
            "base-uri 'none'; frame-ancestors 'none'; form-action 'self'"
        )
        return response

    @app.post("/api/login")
    async def login(body: Login, request: Request):
        result = await auth.login(request.client.host, body.username, body.password)
        if isinstance(result, int):
            raise HTTPException(result, "limited" if result == 429 else "credentials")
        auth.sessions.pop(request.cookies.get(COOKIE), None)
        session = auth.lookup(result)
        response = JSONResponse({"role": session.role, "csrf": session.csrf})
        response.set_cookie(COOKIE, result, max_age=28800, httponly=True, samesite="strict")
        return response

    @app.post("/api/logout")
    async def logout(request: Request):
        auth.sessions.pop(request.cookies.get(COOKIE), None)
        for signal in listeners:
            signal.set()
        response = JSONResponse({"ok": True})
        response.delete_cookie(COOKIE)
        return response

    @app.get("/api/session")
    async def session(request: Request):
        current = request.state.session
        return {"role": current.role, "csrf": current.csrf}

    @app.get("/api/state")
    async def state():
        return snapshot()

    @app.get("/api/history")
    async def history():
        return store.history()

    async def check_archive(hours):
        if hours not in WINDOWS:
            raise HTTPException(422, "invalid")
        await flush()
        if not store.archive or archive.failed:
            raise HTTPException(503, "storage")

    @app.get("/api/samples")
    async def samples(hours: int = 24):
        await check_archive(hours)
        return await asyncio.to_thread(archive.series, hours, store.wall())

    @app.get("/api/log/{kind}")
    async def log(kind: str, hours: int = 24):
        if kind not in ("watering", "alert"):
            raise HTTPException(404, "invalid")
        await check_archive(hours)
        return await asyncio.to_thread(archive.log, kind, hours, store.wall())

    @app.get("/api/export.csv")
    async def export(hours: int = 24):
        await check_archive(hours)
        return StreamingResponse(archive.export(hours, store.wall()), media_type="text/csv",
            headers={"Content-Disposition": f'attachment; filename="greenhouse-{hours}h.csv"'})

    @app.get("/api/events")
    async def events():
        return list(store.events)

    @app.get("/api/schedules")
    async def schedules():
        if not scheduler.ready:
            raise HTTPException(503, "storage")
        return scheduler.snapshot()

    async def change_schedule(request, key, version, spec):
        if request.state.session.role != "operator":
            raise HTTPException(403, "forbidden")
        try:
            await scheduler.change(key, version, spec)
        except CommandError as error:
            raise HTTPException(409, str(error)) from error
        except sqlite3.Error as error:
            raise HTTPException(503, "storage") from error
        return scheduler.snapshot()

    @app.post("/api/schedules")
    async def create_schedule(request: Request, body: Schedule):
        return await change_schedule(request, None, 0, body)

    @app.put("/api/schedules/{key}")
    async def update_schedule(key: str, version: int, request: Request, body: Schedule):
        return await change_schedule(request, key, version, body)

    @app.delete("/api/schedules/{key}")
    async def delete_schedule(key: str, version: int, request: Request):
        return await change_schedule(request, key, version, None)

    @app.post("/api/commands", status_code=202)
    async def command(request: Request, body: dict):
        if request.state.session.role != "operator":
            raise HTTPException(403, "forbidden")
        try:
            store.send(body, broker.publish, request.headers.get("x-confirm-action") == "yes")
        except CommandError as error:
            raise HTTPException(422 if str(error) == "invalid" else 409, str(error)) from error
        return {"status": "pending"}

    @app.websocket("/ws")
    async def live(ws: WebSocket):
        token = ws.cookies.get(COOKIE)
        if not allowed(ws.headers) or not auth.lookup(token):
            await ws.close(code=1008)
            return
        await ws.accept()
        signal = asyncio.Event()
        listeners.add(signal)
        try:
            while auth.lookup(token):
                signal.clear()
                await asyncio.wait_for(
                    ws.send_json({"state": snapshot(), "events": list(store.events)[:20]}), 5
                )
                with suppress(TimeoutError):
                    await asyncio.wait_for(signal.wait(), 2)
            await ws.close(code=4001)
        except (WebSocketDisconnect, OSError, TimeoutError):
            pass
        finally:
            listeners.discard(signal)

    @app.get("/")
    async def home():
        return FileResponse(STATIC / "index.html")

    app.mount("/static", StaticFiles(directory=STATIC))
    return app


if __name__ == "__main__":
    import uvicorn

    application = create_app()
    uvicorn.run(
        application,
        host=os.getenv("WEB_HOST", "127.0.0.1"),
        port=int(os.getenv("WEB_PORT", "8080")),
        proxy_headers=False,
    )
