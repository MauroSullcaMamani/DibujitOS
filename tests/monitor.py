#!/usr/bin/env python3
"""Check that events from the actual QEMU COM2 reach the WebSocket."""
import argparse
import asyncio
import json
import os
import socket
import subprocess
import sys
from pathlib import Path

from websockets.asyncio.client import connect

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.monitor.server import validate


def port():
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        return listener.getsockname()[1]


async def collect(http, vm, out):
    host = f"127.0.0.1:{http}"
    for _ in range(100):
        try:
            ws = await connect(f"ws://{host}/ws", origin=f"http://{host}", open_timeout=1)
            break
        except OSError:
            await asyncio.sleep(0.1)
    else:
        raise AssertionError("WebSocket unavailable")
    phase = 0
    seen_switch = False
    try:
        async with asyncio.timeout(30):
            async for frame in ws:
                batch = json.loads(frame)
                for event in batch["events"]:
                    assert validate(json.dumps(event).encode())
                    out.write(json.dumps(event) + "\n")
                    seen_switch |= event["type"] == "switch"
                    if event["type"] != "snapshot":
                        continue
                    edges = {tuple(edge) for edge in event["edges"]}
                    if phase == 0:
                        vm.stdin.write(b"deadlock demo\r")
                        vm.stdin.flush()
                        phase = 1
                    elif phase == 1 and any((b, a) in edges for a, b in edges):
                        vm.stdin.write(b"deadlock recover\r")
                        vm.stdin.flush()
                        phase = 2
                    elif phase == 2 and not edges and seen_switch:
                        return
    finally:
        await ws.close()
    raise AssertionError(f"Incomplete deadlock trace, phase {phase}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--qemu", required=True)
    parser.add_argument("--iso", required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    assert validate(b"broken") is None
    assert validate(b" " * 1025) is None
    assert validate(b'{"v":1,"seq":1,"tick":1,"cpu":0,"type":"switch","from":1}') is None
    args.out.mkdir(parents=True, exist_ok=True)
    http, serial = port(), port()
    with (args.out / "monitor-com1.log").open("wb") as console, (
        args.out / "monitor-websocket.ndjson"
    ).open("w") as events, (args.out / "monitor-server.log").open("wb") as server_log:
        vm = subprocess.Popen([
            args.qemu, "-machine", "pc,accel=tcg", "-cpu", "max", "-smp", "2",
            "-m", "256M", "-cdrom", args.iso, "-display", "none", "-monitor", "none",
            "-serial", "stdio", "-serial", f"tcp:127.0.0.1:{serial},server=on,wait=off",
        ], stdin=subprocess.PIPE, stdout=console, stderr=subprocess.STDOUT)
        server = subprocess.Popen([
            sys.executable, "-m", "uvicorn", "tools.monitor.server:app",
            "--host", "127.0.0.1", "--port", str(http),
        ], stdout=server_log, stderr=subprocess.STDOUT,
           env={**os.environ, "DIBUJITOS_SERIAL_PORT": str(serial)})
        try:
            asyncio.run(collect(http, vm, events))
        finally:
            for process in (vm, server):
                if process.poll() is None:
                    process.terminate()
                    process.wait(timeout=5)
    print("PASS monitor COM2 → FastAPI → WebSocket")


if __name__ == "__main__":
    main()
