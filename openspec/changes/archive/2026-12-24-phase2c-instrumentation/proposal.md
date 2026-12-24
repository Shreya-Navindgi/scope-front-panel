# Proposal

## Why

The 1-hour runs must show with numbers that the panel stays fast and does not leak. The panel cannot yet report its frame rate, exercise itself, leak on purpose, or keep a log. This change adds those four things, so the monitor in phase 3 has something to read and a known fault to catch.

## What Changes

- **Stats:** one JSON line per second, to stdout by default, or to a one-line file, or off (`--stats`). A stalled reader never slows the panel.
- **Soak mode:** `--soak [--seed N]` changes a random setting every 2 to 5 seconds, repeatably for a seed.
- **Leak injection:** `--inject-leak [KB/min]` leaks memory on purpose at a known rate.
- **Logger:** `--log <file>`, with timestamp, level, category and thread. It records the start-up configuration, buffer sizes, every settings change, once-per-second timing summaries, memory every 10 seconds, and warnings including those from QML.
- Unit tests for all four, and updated `README.md` and `docs/ARCHITECTURE.md`.

Out of scope: the monitor (phase 3) and the 1-hour runs (phase 4).

## Capabilities

### New Capabilities

- `stats-output`: the once-per-second status line and how it is delivered
- `soak-mode`: repeatable random operation of the panel
- `leak-injection`: deliberate memory growth at a known rate
- `logging`: the log file, what it records and how often

### Modified Capabilities

- `app-startup`: the start-up report also covers flags and the Qt version, and invalid flag values are refused

## Impact

- **New code**: `app/src/common/` (logger, stats, timing, memory, leak injector), `app/src/control/` (soak driver, settings log), five tests.
- **Changed code**: `main.cpp`; `SignalPath`, `RecordProcessor` and `FrameCounter` gain timing.
- **Behaviour**: start-up messages move from the terminal to the log file. The terminal shows stats lines unless `--stats off` is given.
- **Dependencies**: none new. Linux only, as before.
