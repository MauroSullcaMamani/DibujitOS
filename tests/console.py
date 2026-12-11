#!/usr/bin/env python3
"""Drive the guest over COM1 and save its transcript."""
import argparse
import os
import pathlib
import re
import selectors
import shlex
import shutil
import subprocess
import tempfile
import time

PROMPT = rb"dibujitos> "


class Console:
    def __init__(self, args, logfile):
        self.process = subprocess.Popen(
            args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT
        )
        self.selector = selectors.DefaultSelector()
        self.selector.register(self.process.stdout, selectors.EVENT_READ)
        self.pending = b""
        self.log = logfile
        self.log.write(("COMMAND " + shlex.join(args) + "\n").encode())

    def expect(self, regex, timeout=20):
        pattern = re.compile(regex)
        deadline = time.monotonic() + timeout
        while True:
            match = pattern.search(self.pending)
            if match:
                result = self.pending[:match.end()]
                self.pending = self.pending[match.end():]
                return result.decode(errors="replace")
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not self.selector.select(remaining):
                raise AssertionError(f"Timeout waiting for {regex!r}: {self.pending[-1200:]!r}")
            chunk = os.read(self.process.stdout.fileno(), 8192)
            if not chunk:
                raise AssertionError(f"Guest exited waiting for {regex!r}: {self.pending[-1200:]!r}")
            self.log.write(chunk)
            self.log.flush()
            self.pending += chunk
            if b"PANIC" in self.pending:
                raise AssertionError(self.pending.decode(errors="replace"))

    def send(self, command):
        self.process.stdin.write(command.encode() + b"\r")
        self.process.stdin.flush()

    def command(self, command):
        self.send(command)
        output = self.expect(PROMPT)
        self.log.write(f"HOST observed command completion: {command}\n".encode())
        return output.partition("\n")[2].removesuffix("dibujitos> ")

    def finish(self):
        if self.process.wait(timeout=10) != 33:
            raise AssertionError("Guest failed to exit through isa-debug-exit")

    def close(self):
        if self.process.poll() is None:
            self.process.kill()
            self.process.wait()
        self.selector.close()
        self.process.stdin.close()
        self.process.stdout.close()


def contains(output, pattern):
    if not re.search(pattern, output, re.IGNORECASE):
        raise AssertionError(f"Missing {pattern!r}: {output[-1600:]}")


def check_progress(console):
    for policy in ("fcfs", "priority", "sjf", "rr"):
        contains(console.command(f"sched {policy}"), rf"sched {policy}")
        output = console.command("spawn short")
        tid = re.search(r"spawn TID=([1-9][0-9]*)", output)
        if tid is None:
            raise AssertionError(output)
        signature = rf"(?m)^\d+ {tid[1]} \d+ EXITED\b"
        deadline = time.monotonic() + 4
        while not re.search(signature, console.command("ps")):
            if time.monotonic() >= deadline:
                raise AssertionError(f"{policy}: TID {tid[1]} stayed active")


def normal(console, cpu_count):
    startup = console.expect(PROMPT)
    contains(startup, r"\bBOOT limine\b")
    contains(startup, r"\bREADY\b")
    menu = console.command("help")
    contains(menu, r"(?s)Procesos y CPU.*Memoria.*memtest.*Sincronización")
    contains(console.command("ma\tsched"), r"(?s)Uso +sched.*Opciones.*prioridad")
    contains(console.command("deadlock --help"), r"(?s)Opciones.*recover.*order")
    contains(console.command("no-existe"), r"comando|unknown")
    if cpu_count == 1:
        check_progress(console)
    for command, pattern in (
        ("cpuinfo", rf"CPU online={cpu_count}\b"),
        ("spawn", r"spawn TID=[1-9][0-9]*"),
        ("ps", r"PID TID CPU STATE[^\n]+\n.*shell"),
        ("mkdir /prueba", None),
        ("touch /prueba/log", None),
        ("write /prueba/log mensaje-r8", None),
        ("cat /prueba/log", r"mensaje-r8"),
        ("rm /prueba/log", None),
        ("cat /prueba/log", r"no |error|falt|encontr|ENOENT"),
        ("cat /ruta-inexistente/log", r"no |error|falt|encontr|ENOENT"),
        ("stat /proc/meminfo", r"proc read-only"),
        ("write /proc/meminfo denied", r"error 13"),
        ("memtest", r"PASS memory"),
        ("segtest", r"segment valid -> page mapped[\s\S]+segment limit rejected[\s\S]+segment permission rejected[\s\S]+PASS segments"),
        ("userfault", r"USER FAULT vector=6[\s\S]+PASS user fault"),
        ("ring3", r"PASS ring3"),
        ("swaptest", r"Clock sequential faults=[1-9]\d*[\s\S]+PASS swap"),
        ("swapbench", r"Clock sequential[\s\S]+FIFO sequential[\s\S]+Clock locality[\s\S]+FIFO locality[\s\S]+PASS swapbench"),
        ("schedbench", r"rr job=1[\s\S]+fcfs job=1[\s\S]+priority job=1[\s\S]+sjf job=1[\s\S]+PASS schedbench"),
        ("bench", rf"workers simultáneos={cpu_count} RR preempt PASS[\s\S]+PASS FCFS order=1,1,2,2"),
        ("sync demo", r"mutex total=800 productor-consumidor=128[\s\S]+PASS sync"),
        ("deadlock demo", r"(?m)^(\d+) -> (\d+)\r?\n\2 -> \1\r?\nciclo detectado"),
        ("deadlock scan", r"ciclo detectado"),
        ("de\tord\t", r"PASS lock order"),
        ("deadlock recover", r"PASS deadlock recover"),
        ("deadlock scan", r"sin ciclo"),
        ("deadlock demo", r"ciclo detectado"),
        ("deadlock recover", r"PASS deadlock recover"),
    ):
        result = console.command(command)
        if pattern:
            contains(result, pattern)
    console.send("shutdown")
    console.finish()


def main():
    opts = argparse.ArgumentParser(description=__doc__)
    opts.add_argument("--qemu", required=True)
    opts.add_argument("--iso", type=pathlib.Path, required=True)
    opts.add_argument("--out", type=pathlib.Path, required=True)
    opts.add_argument("--cpus", nargs="+", type=int, default=[1, 2, 4])
    opts.add_argument("--accel", default="tcg")
    opts.add_argument("--cpu", default="max")
    opts.add_argument("--firmware", type=pathlib.Path, help="Optional UEFI code image")
    opts.add_argument("--firmware-vars", type=pathlib.Path, help="Matching UEFI variables template")
    args = opts.parse_args()
    if bool(args.firmware) != bool(args.firmware_vars):
        opts.error("--firmware and --firmware-vars must be supplied together")
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        disk = pathlib.Path(tmp, "swap.raw")
        for count in args.cpus:
            vm = [
                args.qemu, "-boot", "d", "-cdrom", str(args.iso),
                "-machine", f"pc,accel={args.accel}", "-cpu", args.cpu, "-smp", str(count),
                "-m", "256M",
                "-display", "none", "-monitor", "none", "-serial", "stdio", "-no-reboot",
                "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04",
            ]
            if args.firmware:
                variables = pathlib.Path(tmp, "uefi-vars.fd")
                shutil.copyfile(args.firmware_vars, variables)
                vm.extend(("-drive", f"if=pflash,unit=0,format=raw,readonly=on,file={args.firmware}",
                           "-drive", f"if=pflash,unit=1,format=raw,file={variables}"))
            with disk.open("wb") as image:
                image.write(b"DIBUJITOS-SWAP1")
                image.truncate(1024 * 1024)
            vm.extend(("-drive", f"if=ide,index=0,format=raw,file={disk}"))
            with (args.out / f"smoke-{count}cpu.log").open("wb") as log:
                console = Console(vm, log)
                try:
                    normal(console, count)
                    log.write(f"HOST PASS smoke {count} CPU\n".encode())
                    print(f"PASS smoke {count} CPU")
                finally:
                    console.close()


if __name__ == "__main__":
    main()
