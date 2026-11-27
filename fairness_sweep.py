#!/usr/bin/env python3
import argparse
import csv
import math
import re
import subprocess
from pathlib import Path

LOCKS = ("tas", "ttas", "ttas_backoff", "ticket", "pthread_mutex")
RESULT_RE = re.compile(
    r"lock=(\S+) N=(\d+) counts=([0-9,]+) "
    r"max_min_ratio=([0-9.inf]+) jain=([0-9.]+) total=(\d+)"
)
FIELDS = [
    "lock", "N", "C", "duration_s", "thread", "acquisitions",
    "max_min_ratio", "jain_index", "total_acquisitions",
]


def run_case(binary: Path, lock: str, n: int, c: int, seconds: int) -> list[dict]:
    result = subprocess.run(
        [str(binary), lock, str(n), str(c), str(seconds)],
        check=True,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    match = RESULT_RE.fullmatch(result.stdout.strip())
    if not match:
        raise RuntimeError(f"Could not parse {lock}, N={n}: {result.stdout.strip()}")

    actual_lock, actual_n, counts_text, ratio_text, jain_text, total_text = match.groups()
    counts = [int(value) for value in counts_text.split(",")]
    if actual_lock != lock or int(actual_n) != n or len(counts) != n:
        raise RuntimeError(f"Unexpected result for {lock}, N={n}")

    total = sum(counts)
    if total != int(total_text):
        raise RuntimeError(f"Acquisition counts do not match shared total for {lock}, N={n}")

    minimum, maximum = min(counts), max(counts)
    max_min_ratio = maximum / minimum if minimum else 0.0
    sum_squares = sum(count * count for count in counts)
    jain_index = total * total / (n * sum_squares) if sum_squares else 0.0
    if not math.isclose(max_min_ratio, float(ratio_text), rel_tol=0.000002) or not math.isclose(
        jain_index, float(jain_text), rel_tol=0.000002
    ):
        raise RuntimeError(f"Fairness metrics do not match counts for {lock}, N={n}")

    print(f"{lock},N={n},max/min={max_min_ratio:.6f},Jain={jain_index:.6f}")
    return [
        {
            "lock": lock,
            "N": n,
            "C": c,
            "duration_s": seconds,
            "thread": tid,
            "acquisitions": count,
            "max_min_ratio": f"{max_min_ratio:.6f}",
            "jain_index": f"{jain_index:.6f}",
            "total_acquisitions": total,
        }
        for tid, count in enumerate(counts)
    ]


def main() -> None:
    parser = argparse.ArgumentParser(description="Run fairness tests and write per-lock CSV files")
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--h", type=int, required=True)
    parser.add_argument("--c", type=int, default=64)
    parser.add_argument("--seconds", type=int, default=1)
    parser.add_argument("--output-dir", type=Path, default=Path("csv"))
    args = parser.parse_args()

    if args.h <= 0 or args.c <= 0 or args.seconds <= 0:
        parser.error("--h, --c, and --seconds must be positive")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    rows_by_lock = {lock: [] for lock in LOCKS}
    for lock in LOCKS:
        for n in (args.h, 2 * args.h):
            rows_by_lock[lock].extend(run_case(args.binary, lock, n, args.c, args.seconds))

    for lock, rows in rows_by_lock.items():
        output_path = args.output_dir / f"fairness_{lock}.csv"
        with output_path.open("w", newline="") as csv_file:
            writer = csv.DictWriter(csv_file, fieldnames=FIELDS)
            writer.writeheader()
            writer.writerows(rows)
        print(f"Wrote {output_path}")


if __name__ == "__main__":
    main()