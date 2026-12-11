"""Read-only COM2 to WebSocket bridge."""
import asyncio
import json
import os
from collections import deque
from contextlib import asynccontextmanager
from pathlib import Path

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.staticfiles import StaticFiles

MAX_LINE = 1024
history = deque(maxlen=512)
invalid = 0
generation = 0


def number(value):
    return type(value) is int and 0 <= value < 2**64


def validate(line):
    if len(line) > MAX_LINE:
        return None
    try:
        item = json.loads(line)
    except (ValueError, UnicodeError, RecursionError):
        return None
    if not isinstance(item, dict) or type(item.get("v")) is not int or item["v"] != 1:
        return None
    if not all(number(item.get(key)) for key in ("seq", "tick", "cpu")) or item["cpu"] >= 4:
        return None
    kind = item.get("type")
    if kind in ("switch", "wait"):
        if not all(number(item.get(key)) for key in ("from", "to")):
            return None
        if kind == "wait" and type(item.get("active")) is not bool:
            return None
    elif kind == "snapshot":
        ticks = item.get("ticks")
        if not isinstance(ticks, list) or not 1 <= len(ticks) <= 4 or not all(map(number, ticks)):
            return None
        if not all(number(item.get(key)) for key in ("frames", "free", "dropped")):
            return None
        edges = item.get("edges")
        if not isinstance(edges, list) or len(edges) > 24:
            return None
        if not all(isinstance(edge, list) and len(edge) == 2
                   and all(number(tid) and 0 < tid < 2**32 for tid in edge) for edge in edges):
            return None
        if item["free"] > item["frames"]:
            return None
    else:
        return None
    return item


async def receive():
    global invalid, generation
    port = int(os.environ.get("DIBUJITOS_SERIAL_PORT", "4444"))
    while True:
        try:
            reader, writer = await asyncio.open_connection("127.0.0.1", port, limit=MAX_LINE)
        except OSError:
            await asyncio.sleep(1)
            continue
        try:
            while line := await reader.readline():
                item = validate(line)
                if item is None:
                    invalid += 1
                    continue
                if history and item["seq"] <= history[-1]["seq"]:
                    history.clear()
                    generation += 1
                history.append(item)
        except (OSError, ValueError):
            invalid += 1
        finally:
            writer.close()
        await asyncio.sleep(1)


@asynccontextmanager
async def lifespan(_app):
    task = asyncio.create_task(receive())
    try:
        yield
    finally:
        task.cancel()
        await asyncio.gather(task, return_exceptions=True)


app = FastAPI(lifespan=lifespan)


@app.websocket("/ws")
async def stream(socket: WebSocket):
    origin = socket.headers.get("origin", "")
    host = socket.headers.get("host", "")
    if origin not in {f"http://{host}", "http://127.0.0.1:5173", "http://localhost:5173"}:
        await socket.close(code=1008)
        return
    await socket.accept()
    cursor, last_generation = -1, -1
    try:
        while True:
            reset = generation != last_generation
            if reset:
                cursor, last_generation = -1, generation
            batch = [item for item in history if item["seq"] > cursor]
            if batch:
                cursor = batch[-1]["seq"]
            await socket.send_json({"events": batch, "invalid": invalid, "reset": reset})
            await asyncio.sleep(0.2)
    except (WebSocketDisconnect, RuntimeError, OSError):
        pass


frontend = Path(__file__).parent / "dist"
if frontend.is_dir():
    app.mount("/", StaticFiles(directory=frontend, html=True), name="dashboard")
