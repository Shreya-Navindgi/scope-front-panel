# Proposal

## Why

The project must show with numbers that the panel holds its frame rate and does not leak over an hour. The panel already reports its frame rate and can leak on purpose. This change adds the separate program that measures it from outside, so that phase 4 can run the 1-hour tests with a tool that has been proven on a known leak.

## What Changes

- **Command-line monitor** in Python 3.12 with psutil, in `monitor/`, run as `monitor` or `python -m monitor`. It attaches by `--pid` or `--name`, or launches the panel with `-- <command>`.
- **Drift-free sampling** for up to 60 minutes, every 100 ms to 10 s, with late samples marked and missed ones recorded as gaps.
- **Per sample:** CPU of the process and of each thread, RSS, USS, PSS, private dirty memory, threads, open files, system CPU, available memory, and the panel's own stats.
- **Files as it runs:** `samples.csv`, `threads.csv`, `monitor.log`, `command.txt`, `machine.txt`. A console view shows current values and the last minute.
- **HTML report** with charts, statistics, a PASS/FAIL verdict on memory growth, events, and the monitor's own CPU and memory use.
- pytest tests, a new `docs/DEPLOYMENT.md` with a note on collecting the same numbers on the target, and updated `README.md` and `docs/ARCHITECTURE.md`.
- A 10-minute trial run in `runs/trial-10min/`.

Out of scope: the 1-hour runs and `PERFORMANCE.md` (phase 4), the rest of `DEPLOYMENT.md`, a collector for the target.

## Capabilities

### New Capabilities

- `monitor-target`: finding, launching and following the monitored process
- `monitor-sampling`: when samples are taken and what each contains
- `monitor-output`: the files and console view of a run
- `monitor-report`: statistics, verdict, events and overhead

### Modified Capabilities

None. The panel does not change.

## Impact

- **New code:** `monitor/`, `tests/monitor/`. **New folder:** `runs/`.
- **Dependencies:** psutil and matplotlib, pinned; pytest for the tests. Installed in a virtual environment outside the repository.
- **Platform:** Linux only, kernel 5.3 or later.
