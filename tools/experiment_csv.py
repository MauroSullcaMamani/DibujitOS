"""Extract measured scheduler and pager rows from the QEMU logs."""
import argparse
import csv
import re
from pathlib import Path

CPU = re.compile(r"^(rr|fcfs|priority|sjf) job=(\d+) wait=(\d+) response=(\d+) turnaround=(\d+)$")
SWAP = re.compile(r"^(Clock|FIFO) (sequential|locality) faults=(\d+) reads=(\d+) writes=(\d+)$")


def write_table(path, header, rows):
    with path.open("w", encoding="utf-8", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(header)
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path)
    args = parser.parse_args()
    cpu_rows, swap_rows = [], []
    logs = sorted(args.evidence.glob("smoke-*cpu.log"))
    if not logs:
        parser.error("No QEMU smoke logs in the evidence directory")
    for log in logs:
        cpu_count = int(log.name.removeprefix("smoke-").removesuffix("cpu.log"))
        lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
        if f"HOST PASS smoke {cpu_count} CPU" not in lines:
            parser.error(f"Incomplete QEMU run: {log}")
        cpu = [match.groups() for line in lines if (match := CPU.fullmatch(line))]
        swap = [match.groups() for line in lines if (match := SWAP.fullmatch(line))]
        if len(cpu) != 12 or len(swap) != 5:
            parser.error(f"Unexpected experiment row count in {log}: CPU={len(cpu)}, swap={len(swap)}")
        cpu_rows.extend((cpu_count, *row) for row in cpu)
        swap_rows.extend((cpu_count, *row) for row in swap[1:])
    write_table(args.evidence / "cpu.csv",
                ("vcpu", "policy", "job", "wait_ticks", "response_ticks", "turnaround_ticks"),
                cpu_rows)
    write_table(args.evidence / "swap.csv",
                ("vcpu", "policy", "trace", "faults", "disk_reads", "disk_writes"),
                swap_rows)


if __name__ == "__main__":
    main()
