# Parallel Homework 1

This project builds a multithreaded benchmark and several synchronization implementations. Run commands from the project directory.

## Quick start

```sh
make
make run N=16 F=0.5 LOCK=tas
```

`make` builds the benchmark and PDF. `make run` builds the benchmark if needed and runs it with the specified thread count, fraction, and lock implementation.

## Repository layout

- `scripts/` contains the Python helpers for checking runs, fairness, uncontended cost, and plots. Run them from the project root (or use their Makefile targets) so their `csv/` and `build/` paths resolve correctly.
- `txt/` contains the assignment specification, hardware captures, and project notes in plain-text form.

## Make targets

| Target | Description |
| --- | --- |
| `all` | Build the benchmark (`build/hw1`) and PDF (`build/main.pdf`). This is the default target. |
| `run` | Run the benchmark. Uses `N`, `F`, and `LOCK`. |
| `record-serial` | Run the serial reference three times for `F=0.5` and `F=0.1`, then write median timing and reference output to `scripts/serial_outputs.json`. |
| `check-runs` | Run three correctness and performance samples for one lock configuration, append normal results to `csv/<lock>.csv`, and append `perf` data to `csv/perf/<lock>.csv`. |
| `measure` | Build and run `measure.c`, which calibrates shared and private work costs and reports parameters for the benchmark fractions. |
| `fairness_test` | Build and run a fairness benchmark for TAS, TTAS, TTAS with backoff, ticket, and POSIX mutex locks at `H` and `2H` threads. Each lock runs for `FAIRNESS_SECONDS` seconds with critical-section work size `FAIRNESS_C`. |
| `uncontended_cost` | Run TAS, TTAS, TTAS with backoff, ticket, and POSIX mutex at `N=1`, `F=0.1`; write per-run and median lock/unlock overhead estimates to a CSV. |
| `pdf` | Compile `main.typ` to `build/main.pdf` using Typst. |
| `plots` | Read saved Task 4 timing/perf CSVs, generate speedup plots under `plots/`, and print derived summaries. Set `PLOT_H` when the sweep's hardware-thread count differs from 16. |
| `clean` | Remove the entire `build/` directory. |

### Important variables

| Variable | Default | Used by |
| --- | --- | --- |
| `N` | `16` | `run`, `check-runs`; number of threads |
| `F` | `0.5` | `run`, `check-runs`; allowed values are `0.5` and `0.1` |
| `LOCK` | `no_lock` | `run`, `check-runs`; lock implementation |
| `H` | CPU affinity count | `fairness_test`; base thread count |
| `FAIRNESS_C` | `64` | `fairness_test`; fairness test parameter |
| `FAIRNESS_SECONDS` | `1` | `fairness_test`; duration of each fairness run |
| `UNCONTENDED_RUNS` | `3` | `uncontended_cost`; repetitions per lock |
| `UNCONTENDED_CSV` | `csv/uncontended_cost.csv` | `uncontended_cost`; output CSV path |
| `USE_PAUSE` | `1` | Adds `-DUSE_PAUSE` to `CFLAGS` when enabled |
| `CC`, `CFLAGS`, `LDLIBS`, `TYPST` | Standard defaults | Customize compilation or Typst invocation |

Supported `LOCK` values for the benchmark:

```text
no_lock peterson_plain peterson_volatile peterson_fixed tas ttas
ttas_backoff ticket pthread_mutex
```

## Examples

Build everything:

```sh
make
```

Run 16 threads with half of the work in the critical section and no lock:

```sh
make run N=16 F=0.5 LOCK=no_lock
```

Run a two-thread Peterson implementation with the 10% fraction:

```sh
make run N=2 F=0.1 LOCK=peterson_fixed
```

Run TTAS with 32 threads:

```sh
make run N=32 F=0.5 LOCK=ttas
```

Override compiler flags or disable pause instructions:

```sh
make clean
make CFLAGS='-O3 -Wall -Wextra -std=c11 -pthread' USE_PAUSE=0
```

Run fairness tests using 8 threads as the base count:

```sh
make fairness_test H=8 FAIRNESS_C=64 FAIRNESS_SECONDS=2
```

Compile or clean generated output:

```sh
make pdf
make plots
make clean
```

## Fairness testing

`make fairness_test` runs five lock implementations automatically:

```text
tas ttas ttas_backoff ticket pthread_mutex
```

For each implementation, it runs once with `H` threads and once with `2H` threads. `H` defaults to `nproc`, `FAIRNESS_C` defaults to `64`, and `FAIRNESS_SECONDS` defaults to `1`.

```sh
make fairness_test
make fairness_test H=8 FAIRNESS_C=64 FAIRNESS_SECONDS=2
```

The target passes the lock name, thread count, critical-section work size, and duration directly to `build/fairness_test`:

```sh
./build/fairness_test ticket 16 64 1
```

Direct invocation validates the same arguments:

- Lock: `tas`, `ttas`, `ttas_backoff`, `ticket`, or `pthread_mutex`
- `N`: positive thread count
- `C`: positive critical-section work size
- Duration: positive run duration in seconds

Each run reports per-thread acquisition counts, `max_min_ratio`, Jain's fairness index (`jain`), and the total shared-work operations. Higher Jain values indicate more even access; `1.0` is perfectly even.

## Uncontended lock cost

Run the five Task 3 locks with one thread at `F=0.1`:

```sh
make uncontended_cost
make uncontended_cost UNCONTENDED_RUNS=5 UNCONTENDED_CSV=csv/uncontended_custom.csv
```

The target reuses `build/hw1`; no separate C benchmark is needed. Each invocation reports both the one-thread locked time and its serial reference time. The estimated cost per lock/unlock is `(T_lock - T_serial) / total_iterations`, and `speedup` is `T_serial / T_lock`. The CSV contains each run, its correctness status, and that lock's median overhead estimate across successful measurements. Small or negative estimates can occur from timing noise, so interpret them as approximate uncontended costs.

## Checking runs with `check_runs.py`

`scripts/check_runs.py` first establishes a serial reference, then compares benchmark output and records timing/performance metrics.

Create the serial reference before running checks:

```sh
make record-serial
```

This writes `scripts/serial_outputs.json`. The reference uses `N=1`, `LOCK=no_lock`, and records both allowed `F` values.

Check a lock configuration with the Makefile wrapper:

```sh
make check-runs LOCK=tas N=16 F=0.5
```

The Makefile wrapper always performs three runs. Its results are appended to:

- `csv/tas.csv` for the benchmark measurements
- `csv/perf/tas.csv` for Linux `perf` counters

You can call `check_runs.py` directly for the same check or choose an alternate CSV file:

```sh
python3 scripts/check_runs.py --lock tas --N 16 --F 0.5 --runs 3
python3 scripts/check_runs.py --lock ticket --N 32 --F 0.1 --runs 3 --csv csv/custom_ticket.csv
```

Direct invocation supports:

- `--lock`: one of the lock implementations listed above
- `--N`: thread count
- `--F`: `0.5` or `0.1`
- `--runs`: currently fixed to `3`
- `--H`: host/core count used when calculating Karp-Flatt efficiency
- `--csv`: alternate normal-output CSV path
- `--record-serial`: create `scripts/serial_outputs.json`
- `--peterson-sweep`: run the special two-thread sweep for the three Peterson variants

Example of the Peterson sweep:

```sh
python3 scripts/check_runs.py --record-serial
python3 scripts/check_runs.py --peterson-sweep
```

Each run is marked `ok=1` and `status=correct` only if the histogram, total, and maximum score match the serial reference. Otherwise it is reported as `incorrect`, or as a timeout/exit status for runs that cannot complete normally.
