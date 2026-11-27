#!/usr/bin/env python3
import argparse
import csv
import re
import statistics
import subprocess
from pathlib import Path

LOCKS = ("tas", "ttas", "ttas_backoff", "ticket", "pthread_mutex")
TOTAL_ITERS = 10_000_000
PARALLEL_RE = re.compile(
    r"RESULT parallel_ns=(\d+) total=(\d+) max_score=(\d+) hist=([\d,]+)"
)
SERIAL_RE = re.compile(
    r"SERIAL_RESULT total=(\d+) max_score=(\d+) hist=([\d,]+)"
)
SERIAL_TIME_RE = re.compile(r"Total time \(serial\): (\d+) ns")
FIELDS = [
    "lock", "N", "F", "run", "total_iters", "parallel_time_s",
    "serial_time_s", "speedup", "lock_unlock_overhead_ns",
    "median_lock_unlock_overhead_ns", "ok", "status",
]


def run_case(binary: Path, lock: str, run_number: int) -> dict:
    try:
        result = subprocess.run(
            [str(binary), "1", "0.1", lock],
            check=False,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=60,
        )
    except subprocess.TimeoutExpired:
        return {
            "lock": lock,
            "N": 1,
            "F": "0.1",
            "run": run_number,
            "total_iters": TOTAL_ITERS,
            "ok": 0,
            "status": "timeout",
        }

    parallel = PARALLEL_RE.search(result.stdout)
    serial = SERIAL_RE.search(result.stdout)
    serial_time = SERIAL_TIME_RE.search(result.stdout)
    if result.returncode != 0 or not parallel or not serial or not serial_time:
        return {
            "lock": lock,
            "N": 1,
            "F": "0.1",
            "run": run_number,
            "total_iters": TOTAL_ITERS,
            "ok": 0,
            "status": f"exit_{result.returncode}" if result.returncode else "parse_error",
        }

    parallel_ns, parallel_total, parallel_max, parallel_hist = parallel.groups()
    serial_total, serial_max, serial_hist = serial.groups()
    parallel_ns = int(parallel_ns)
    serial_ns = int(serial_time.group(1))
    parallel_total = int(parallel_total)
    ok = int(
        parallel_total == int(serial_total)
        and parallel_max == serial_max
        and parallel_hist == serial_hist
        and parallel_total == TOTAL_ITERS
        and len(parallel_hist.split(",")) == 64
    )
    overhead_ns = (parallel_ns - serial_ns) / parallel_total if parallel_total else None
    return {
        "lock": lock,
        "N": 1,
        "F": "0.1",
        "run": run_number,
        "total_iters": parallel_total,
        "parallel_time_s": f"{parallel_ns / 1e9:.9f}",
        "serial_time_s": f"{serial_ns / 1e9:.9f}",
        "speedup": f"{serial_ns / parallel_ns:.6f}" if parallel_ns else "",
        "lock_unlock_overhead_ns": f"{overhead_ns:.3f}" if overhead_ns is not None else "",
        "_overhead_ns": overhead_ns,
        "ok": ok,
        "status": "correct" if ok else "incorrect",
    }


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Measure one-thread lock overhead against the serial benchmark"
    )
    parser.add_argument("--binary", type=Path, default=Path("build/hw1"))
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--output", type=Path, default=Path("csv/uncontended_cost.csv"))
    args = parser.parse_args()
    if args.runs <= 0:
        parser.error("--runs must be positive")
    if not args.binary.is_file():
        parser.error(f"benchmark binary not found: {args.binary}")

    rows = []
    for lock in LOCKS:
        lock_rows = [run_case(args.binary, lock, run_number) for run_number in range(1, args.runs + 1)]
        estimates = [row["_overhead_ns"] for row in lock_rows if row.get("_overhead_ns") is not None]
        median = statistics.median(estimates) if estimates else None
        for row in lock_rows:
            row["median_lock_unlock_overhead_ns"] = f"{median:.3f}" if median is not None else ""
            row.pop("_overhead_ns", None)
            rows.append(row)
            print(
                f"{lock},run={row['run']},time_s={row.get('parallel_time_s', '')},"
                f"overhead_ns={row.get('lock_unlock_overhead_ns', '')},status={row['status']}"
            )

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=FIELDS)
        writer.writeheader()
        writer.writerows(rows)
    print(f"Wrote {args.output}")


if __name__ == "__main__":
    main()