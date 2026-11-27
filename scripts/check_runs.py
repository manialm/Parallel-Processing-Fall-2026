#!/usr/bin/env python3
import argparse
import csv
import json
import os
import re
import statistics
import subprocess
from pathlib import Path

SERIAL_FILE = Path(__file__).resolve().parent / "serial_outputs.json"
CSV_FIELDS = [
    "lock", "N", "F", "run", "time_s", "serial_time_s",
    "speedup", "karp_flatt_e", "ops_min", "ops_max", "ok", "status",
]
PERF_FIELDS = [
    "lock", "N", "F", "run", "task_clock_ms", "context_switches",
    "cycles", "instructions", "ipc", "cache_misses", "perf_status",
]
ALLOWED_F = {"0.5": 0.5, "0.1": 0.1}
ALLOWED_LOCKS = {
    "no_lock",
    "peterson_plain",
    "peterson_volatile",
    "peterson_fixed",
    "tas",
    "ttas",
    "ttas_backoff",
    "ticket",
    "pthread_mutex",
}


def run_program(n: int, f: str, lock: str) -> str:
    completed = subprocess.run(
        ["make", "run", f"N={n}", f"F={f}", f"LOCK={lock}"],
        check=True,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=60,
    )
    return completed.stdout


def parse_result(output: str) -> dict:
    match = re.search(
        r"RESULT parallel_ns=(\d+) total=(\d+) max_score=(\d+) hist=([\d,]+)",
        output,
    )
    if not match:
        raise RuntimeError("Could not find RESULT line in program output")

    parallel_ns = int(match.group(1))
    hist = [int(value) for value in match.group(4).split(",")]
    if len(hist) != 64:
        raise RuntimeError(f"Expected 64 histogram buckets, found {len(hist)}")

    return {
        "parallel_ns": parallel_ns,
        "time_s": parallel_ns / 1_000_000_000,
        "total": int(match.group(2)),
        "max_score": int(match.group(3)),
        "hist": hist,
    }


def parse_serial(output: str) -> dict:
    match = re.search(
        r"SERIAL_RESULT total=(\d+) max_score=(\d+) hist=([\d,]+)",
        output,
    )
    if not match:
        raise RuntimeError("Could not find SERIAL_RESULT line")

    hist = [int(value) for value in match.group(3).split(",")]
    if len(hist) != 64:
        raise RuntimeError(f"Expected 64 serial histogram buckets, found {len(hist)}")

    time_match = re.search(r"Total time \(serial\): (\d+) ns", output)
    if not time_match:
        raise RuntimeError("Could not find serial time")

    return {
        "hist": hist,
        "total": int(match.group(1)),
        "max_score": int(match.group(2)),
        "serial_ns": int(time_match.group(1)),
    }


def record_serial() -> None:
    serial_outputs = {}
    for f in ("0.5", "0.1"):
        print(f"Recording serial reference: F={f}")
        samples = [parse_serial(run_program(1, f, "no_lock")) for _ in range(3)]
        serial_outputs[f] = {
            "hist": samples[1]["hist"],
            "total": samples[1]["total"],
            "max_score": samples[1]["max_score"],
            "serial_ns": int(statistics.median(sample["serial_ns"] for sample in samples)),
        }

    SERIAL_FILE.write_text(json.dumps(serial_outputs, indent=2) + "\n")
    print(f"Stored serial outputs in {SERIAL_FILE}")


def run_performance(n: int, f: str, lock: str) -> tuple[str, dict]:
    perf_events = "task-clock,context-switches,cycles,instructions,cache-misses"
    completed = subprocess.run(
        [
            "perf", "stat", "-e", perf_events, "-x,", "--",
            "./build/hw1", str(n), f, lock,
        ],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=60,
    )

    counters = {
        "task-clock": None,
        "context-switches": None,
        "cycles": None,
        "instructions": None,
        "cache-misses": None,
    }
    for line in completed.stderr.splitlines():
        fields = [field.strip() for field in line.split(",")]
        if len(fields) >= 3:
            event = fields[2].split(":", 1)[0]
            if event in counters:
                try:
                    counters[event] = float(fields[0])
                except ValueError:
                    counters[event] = None

    status = "ok" if completed.returncode == 0 else f"perf_exit_{completed.returncode}"
    if completed.returncode != 0 or "RESULT parallel_ns=" not in completed.stdout:
        output = run_program(n, f, lock)
        return output, {**counters, "perf_status": status}
    return completed.stdout, {**counters, "perf_status": status}


def check_run(lock: str, n: int, f: str, runs: int, h: int, csv_path: Path) -> None:
    if not SERIAL_FILE.exists():
        raise RuntimeError("serial_outputs.json missing; run --record-serial first")

    serial_outputs = json.loads(SERIAL_FILE.read_text())
    if f not in serial_outputs:
        raise RuntimeError(f"No serial reference stored for F={f}")
    expected = serial_outputs[f]
    if "serial_ns" not in expected:
        samples = [parse_serial(run_program(1, f, "no_lock")) for _ in range(3)]
        expected["serial_ns"] = int(statistics.median(sample["serial_ns"] for sample in samples))
        serial_outputs[f] = expected
        SERIAL_FILE.write_text(json.dumps(serial_outputs, indent=2) + "\n")

    perf_path = Path("csv/perf") / f"{lock}.csv"
    csv_path.parent.mkdir(parents=True, exist_ok=True)
    perf_path.parent.mkdir(parents=True, exist_ok=True)
    write_header = not csv_path.exists() or csv_path.stat().st_size == 0
    perf_write_header = not perf_path.exists() or perf_path.stat().st_size == 0
    with csv_path.open("a", newline="") as csv_file, perf_path.open("a", newline="") as perf_file:
        writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
        perf_writer = csv.DictWriter(perf_file, fieldnames=PERF_FIELDS)
        if write_header:
            writer.writeheader()
        if perf_write_header:
            perf_writer.writeheader()

        for run_number in range(1, runs + 1):
            output, perf = run_performance(n, f, lock)
            actual = parse_result(output)
            ok = int(
                actual["hist"] == expected["hist"]
                and actual["total"] == expected["total"]
                and actual["max_score"] == expected["max_score"]
            )

            ops = 100000.0 / actual["time_s"] if actual["time_s"] > 0 else 0.0
            serial_ns = expected.get("serial_ns")
            serial_time_s = serial_ns / 1_000_000_000 if serial_ns else None
            speedup = serial_time_s / actual["time_s"] if serial_time_s and actual["time_s"] > 0 else None

            karp_flatt_e = None
            if 2 <= n <= h and speedup is not None:
                karp_flatt_e = ((1.0 / speedup - 1.0 / n) / (1.0 - 1.0 / n))

            row = {
                "lock": lock,
                "N": n,
                "F": f,
                "run": run_number,
                "time_s": f'{actual["time_s"]:.9f}',
                "serial_time_s": f"{serial_time_s:.9f}" if serial_time_s is not None else "",
                "speedup": f"{speedup:.6f}" if speedup is not None else "",
                "karp_flatt_e": f"{karp_flatt_e:.6f}" if karp_flatt_e is not None else "",
                "ops_min": f'{ops:.3f}',
                "ops_max": f'{ops:.3f}',
                "ok": ok,
                "status": "correct" if ok else "incorrect",
            }
            writer.writerow(row)

            cycles = perf["cycles"]
            instructions = perf["instructions"]
            ipc = instructions / cycles if cycles and instructions is not None else None
            perf_row = {
                "lock": lock,
                "N": n,
                "F": f,
                "run": run_number,
                "task_clock_ms": perf["task-clock"],
                "context_switches": perf["context-switches"],
                "cycles": cycles,
                "instructions": instructions,
                "ipc": f"{ipc:.3f}" if ipc is not None else "",
                "cache_misses": perf["cache-misses"],
                "perf_status": perf["perf_status"],
            }
            perf_writer.writerow(perf_row)
            print(
                f"{lock},N={n},F={f},run={run_number},"
                f"time_s={row['time_s']},ok={ok},perf={perf_row['perf_status']}"
            )


def run_peterson_sweep() -> None:
    if not SERIAL_FILE.exists():
        raise RuntimeError("serial_outputs.json missing; run --record-serial first")

    serial_outputs = json.loads(SERIAL_FILE.read_text())
    for lock in ("peterson_plain", "peterson_volatile", "peterson_fixed"):
        csv_path = Path("csv") / f"{lock}.csv"
        csv_path.parent.mkdir(parents=True, exist_ok=True)
        with csv_path.open("w", newline="") as csv_file:
            writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
            writer.writeheader()

            for f in ("0.1", "0.5"):
                if f not in serial_outputs:
                    raise RuntimeError(f"No serial reference stored for F={f}")
                expected = serial_outputs[f]
                serial_time_s = expected["serial_ns"] / 1_000_000_000

                for run_number in range(1, 4):
                    print(f"Running {lock}, N=2, F={f}, run={run_number}")
                    try:
                        completed = subprocess.run(
                            ["./build/hw1", "2", f, lock],
                            check=False,
                            text=True,
                            stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT,
                            timeout=60,
                        )
                    except subprocess.TimeoutExpired:
                        row = {
                            "lock": lock,
                            "N": 2,
                            "F": f,
                            "run": run_number,
                            "serial_time_s": f"{serial_time_s:.9f}",
                            "ok": 0,
                            "status": "timeout",
                        }
                        writer.writerow(row)
                        csv_file.flush()
                        print(f"{lock},N=2,F={f},run={run_number},status=timeout")
                        continue

                    try:
                        actual = parse_result(completed.stdout)
                    except RuntimeError:
                        row = {
                            "lock": lock,
                            "N": 2,
                            "F": f,
                            "run": run_number,
                            "serial_time_s": f"{serial_time_s:.9f}",
                            "ok": 0,
                            "status": f"exit_{completed.returncode}",
                        }
                        writer.writerow(row)
                        csv_file.flush()
                        print(f"{lock},N=2,F={f},run={run_number},status={row['status']}")
                        continue

                    ok = int(
                        actual["hist"] == expected["hist"]
                        and actual["total"] == expected["total"]
                        and actual["max_score"] == expected["max_score"]
                    )
                    speedup = serial_time_s / actual["time_s"] if actual["time_s"] > 0 else None
                    karp_flatt_e = (
                        (1.0 / speedup - 1.0 / 2) / (1.0 - 1.0 / 2)
                        if speedup is not None
                        else None
                    )
                    ops = 100_000 / actual["time_s"] if actual["time_s"] > 0 else 0.0
                    row = {
                        "lock": lock,
                        "N": 2,
                        "F": f,
                        "run": run_number,
                        "time_s": f"{actual['time_s']:.9f}",
                        "serial_time_s": f"{serial_time_s:.9f}",
                        "speedup": f"{speedup:.6f}" if speedup is not None else "",
                        "karp_flatt_e": f"{karp_flatt_e:.6f}" if karp_flatt_e is not None else "",
                        "ops_min": f"{ops:.3f}",
                        "ops_max": f"{ops:.3f}",
                        "ok": ok,
                        "status": "correct" if ok else "incorrect",
                    }
                    writer.writerow(row)
                    csv_file.flush()
                    print(
                        f"{lock},N=2,F={f},run={run_number},"
                        f"time_s={row['time_s']},status={row['status']}"
                    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Record serial answers and check benchmark runs")
    parser.add_argument("--record-serial", action="store_true")
    parser.add_argument("--peterson-sweep", action="store_true")
    parser.add_argument("--lock", choices=sorted(ALLOWED_LOCKS), default="no_lock")
    parser.add_argument("--N", type=int, default=2)
    default_h = len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else 16
    parser.add_argument("--H", type=int, default=default_h)
    parser.add_argument("--F", choices=ALLOWED_F.keys(), default="0.5")
    parser.add_argument("--runs", type=int, choices=[3], default=3)
    parser.add_argument("--csv", type=Path)
    args = parser.parse_args()

    if args.record_serial:
        record_serial()
    elif args.peterson_sweep:
        run_peterson_sweep()
    else:
        csv_path = args.csv or Path("csv") / f"{args.lock}.csv"
        check_run(args.lock, args.N, args.F, args.runs, args.H, csv_path)


if __name__ == "__main__":
    main()
