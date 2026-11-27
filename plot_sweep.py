#!/usr/bin/env python3
"""Plot the saved Task 4 sweep and print its derived summaries."""

import argparse
import csv
import math
import statistics
from pathlib import Path

import matplotlib.pyplot as plt


LOCKS = ("tas", "ttas", "ttas_backoff", "ticket", "pthread_mutex")
THREAD_COUNTS = (1, 2, 4, 8, 16, 32)
FRACTIONS = (0.5, 0.1)


def load_rows(path):
    with path.open(newline="") as csv_file:
        return list(csv.DictReader(csv_file))


def fmt(value, digits):
    return f"{value:.{digits}f}" if math.isfinite(value) else "NA"


def summarize(root, h):
    summaries = {}
    perf_rows = {}
    for lock in LOCKS:
        for row in load_rows(root / f"{lock}.csv"):
            key = (lock, int(row["N"]), float(row["F"]))
            summaries.setdefault(key, []).append(row)
        for row in load_rows(root / "perf" / f"{lock}.csv"):
            key = (lock, int(row["N"]), float(row["F"]), int(row["run"]))
            perf_rows[key] = row

    result = {}
    expected_counts = set(THREAD_COUNTS)
    for lock in LOCKS:
        for fraction in FRACTIONS:
            counts = {n for (name, n, f) in summaries if name == lock and f == fraction}
            allowed_missing = {32} if lock == "ticket" else set()
            if counts | allowed_missing != expected_counts:
                raise ValueError(
                    f"{lock}, F={fraction}: expected N={sorted(expected_counts)}, "
                    f"found N={sorted(counts)}"
                )
            for n in THREAD_COUNTS:
                if n not in counts:
                    result[(lock, n, fraction)] = {
                        "speedup": math.nan,
                        "e": math.nan,
                        "context_switches": math.nan,
                        "task_clock_ms": math.nan,
                    }
                    continue
                rows = summaries[(lock, n, fraction)]
                valid = [row for row in rows if row["status"] == "correct"]
                if not valid:
                    raise ValueError(f"No correct runs for {lock}, F={fraction}, N={n}")
                times = [float(row["time_s"]) for row in valid]
                serial_times = [float(row["serial_time_s"]) for row in valid]
                speedup = statistics.median(serial_times) / statistics.median(times)
                e_value = math.nan
                if 2 <= n <= h:
                    e_value = (1 / speedup - 1 / n) / (1 - 1 / n)
                paired_perf = [
                    perf_rows[(lock, n, fraction, int(row["run"]))]
                    for row in valid
                    if (lock, n, fraction, int(row["run"])) in perf_rows
                ]
                paired_perf = [row for row in paired_perf if row["perf_status"] == "ok"]
                context_switches = (
                    statistics.median(float(row["context_switches"]) for row in paired_perf)
                    if paired_perf
                    else math.nan
                )
                task_clock = (
                    statistics.median(float(row["task_clock_ms"]) for row in paired_perf)
                    if paired_perf
                    else math.nan
                )
                result[(lock, n, fraction)] = {
                    "speedup": speedup,
                    "e": e_value,
                    "context_switches": context_switches,
                    "task_clock_ms": task_clock,
                }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--h", type=int, default=16, help="hardware-thread count H")
    parser.add_argument("--csv-dir", type=Path, default=Path("csv"))
    parser.add_argument("--output-dir", type=Path, default=Path("plots"))
    args = parser.parse_args()

    data = summarize(args.csv_dir, args.h)
    args.output_dir.mkdir(parents=True, exist_ok=True)
    colors = {
        "tas": "#d1495b",
        "ttas": "#00798c",
        "ttas_backoff": "#edae49",
        "ticket": "#30638e",
        "pthread_mutex": "#5b8e7d",
    }
    labels = {
        "tas": "TAS",
        "ttas": "TTAS",
        "ttas_backoff": "TTAS + backoff",
        "ticket": "Ticket",
        "pthread_mutex": "pthread_mutex_t",
    }

    for fraction in FRACTIONS:
        figure, axis = plt.subplots(figsize=(8.4, 5.2), constrained_layout=True)
        for lock in LOCKS:
            speeds = [data[(lock, n, fraction)]["speedup"] for n in THREAD_COUNTS]
            axis.plot(
                THREAD_COUNTS,
                speeds,
                marker="o",
                linewidth=1.8,
                markersize=5,
                color=colors[lock],
                label=labels[lock],
            )
        amdahl = [1 / (fraction + (1 - fraction) / min(n, args.h)) for n in THREAD_COUNTS]
        axis.plot(
            THREAD_COUNTS,
            amdahl,
            color="#242424",
            linestyle="--",
            linewidth=2,
            label="Amdahl bound (capped at H)",
        )
        axis.set_xscale("log", base=2)
        axis.set_xticks(THREAD_COUNTS, labels=[str(n) for n in THREAD_COUNTS])
        axis.set_xlabel("Threads (N)")
        axis.set_ylabel("Speedup (serial time / parallel time)")
        axis.set_title(f"Lock speedup, F = {fraction:g} (H = {args.h})")
        axis.grid(True, which="major", alpha=0.25)
        axis.legend(frameon=False, ncol=2)
        output = args.output_dir / f"speedup_F_{fraction:g}.png"
        figure.savefig(output, dpi=180)
        plt.close(figure)
        print(f"Saved {output}")

    print(f"\nMedian results at N=H={args.h}")
    print("F,lock,speedup,e,context_switches,task_clock_ms")
    for fraction in FRACTIONS:
        for lock in LOCKS:
            row = data[(lock, args.h, fraction)]
            print(
                f"{fraction:g},{lock},{fmt(row['speedup'], 4)},{fmt(row['e'], 4)},"
                f"{fmt(row['context_switches'], 1)},{fmt(row['task_clock_ms'], 2)}"
            )

    for fraction in FRACTIONS:
        bound = 1 / (fraction + (1 - fraction) / args.h)
        first_below = {}
        for lock in LOCKS:
            first_below[lock] = next(
                (
                    n
                    for n in THREAD_COUNTS
                    if n >= 2
                    and math.isfinite(data[(lock, n, fraction)]["speedup"])
                    and data[(lock, n, fraction)]["speedup"]
                    < 1 / (fraction + (1 - fraction) / min(n, args.h))
                ),
                None,
            )
        measured_at_2h = [
            lock
            for lock in LOCKS
            if math.isfinite(data[(lock, 2 * args.h, fraction)]["speedup"])
        ]
        winner = max(
            measured_at_2h,
            key=lambda lock: data[(lock, 2 * args.h, fraction)]["speedup"],
        )
        at_h = max(LOCKS, key=lambda lock: data[(lock, args.h, fraction)]["speedup"])
        print(
            f"F={fraction:g}: Amdahl cap at H={bound:.3f}; first below per-N bound: "
            + ", ".join(f"{lock}={first_below[lock]}" for lock in LOCKS)
        )
        print(
            f"F={fraction:g}: best at H={args.h}: {at_h}; "
            f"best at 2H={2 * args.h}: {winner}"
        )
        print(f"F={fraction:g}: N=2H lock stats (speedup, context switches, task-clock ms)")
        for lock in LOCKS:
            row = data[(lock, 2 * args.h, fraction)]
            print(
                f"  {lock}: {fmt(row['speedup'], 4)}, "
                f"{fmt(row['context_switches'], 1)}, "
                f"{fmt(row['task_clock_ms'], 2)}"
            )


if __name__ == "__main__":
    main()