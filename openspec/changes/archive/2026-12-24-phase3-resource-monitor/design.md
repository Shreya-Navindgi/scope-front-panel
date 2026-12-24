# Design

## Context

`docs/ARCHITECTURE.md` (2.2, 5.4, 5.6) fixes the components and rules. This document covers what it leaves open.

## Goals / Non-Goals

**Goals:**
- Numbers that are right, and blank when they are not known.
- Under 2% of one core at 1 s, with constant memory.
- Scheduling, CPU calculation, stale data and the fit can be tested without waiting or a real panel.

**Non-Goals:**
- Windows and macOS. A collector for the target.

## Decisions

### 1. One thread, one wait

The main loop waits in `selectors` for the next deadline, the panel's stdout, the target's exit (`pidfd`) or a signal. Exit and Ctrl+C are therefore noticed at once, and nothing needs locks. **Rejected:** a reader thread, and polling for exit.

### 2. Reading the target

- `/proc` is read directly for the target: `stat` for CPU, thread count and start time; `task/<tid>/stat` for threads with their names; `smaps_rollup` for all memory values in one pass, which psutil does not offer (it has no private dirty value). The same files are used on the target device.
- psutil finds processes by name, and gives system CPU, available memory and the machine description.
- CPU time comes in 10 ms ticks. The time between samples is taken next to the read. A thread is known by TID and start time, so a reused TID does not give a negative value; a thread that is new since the last sample counts from zero.
- A process is known by PID and start time. The `pidfd` stays bound to it even if the PID is reused.

### 3. Schedule

Slots 0 to N−1, with N = duration ÷ interval; the run then continues to t0 + duration. On waking in slot m > k, slots k to m−1 are one gap and the sample is taken for slot m. `t_s` is the measured time, not the planned one, so the fit uses true times.

### 4. Launch

- The command gets its own process group. Ctrl+C then reaches only the monitor, which stops the group with SIGTERM, and with SIGKILL after 5 s.
- stderr goes to `app-stderr.log`, so it does not break the live view.
- `env VAR=x program` and `taskset ... program` keep the PID, so they can be used in front of the panel.

### 5. App values

One line per second read once per second can arrive just before or just after a sample, so "same number as last time" would give false blanks. A line is stale 2.5 s after its number was first seen. In file mode, the number found at the start is not trusted until it changes, and the file is checked every 0.5 s. The extra column `app_seq` lets the report count each line once and tell how many it did not see.

### 6. Files and memory

- MB values have three decimals (1 KB), because 20 KB per minute must be visible to the fit.
- Rows are flushed when the next sample would come more than 10 s after the last flush. There is no `fsync`: it protects against power loss, not a crash, and could delay samples.
- Kept in memory: 60 s for the live view, and at most 500 events with a count of the rest.
- matplotlib is loaded only after sampling, so it does not count towards the monitor's memory during the run.
- `run.json` holds what the CSV files do not: options, events, end reason and overhead. `python -m monitor.report <folder>` makes the report again.

### 7. Verdict

- The slope comes from all samples after warm-up. Private dirty memory is a cross-check: if the two slopes differ by more than 10 KB/min, library pages moved in or out of USS, and the report says so.
- One jump in the panel's memory can dominate the fit, as in the trial run. The report names the largest step and the rate without it. The verdict does not change, because leaving out inconvenient data is a decision for a person.
- The panel's own memory moves in steps, mostly up to 200 KB. Less than 2 minutes after warm-up gives no verdict; less than 8 gives one with a warning.

### 8. Installation

`hatchling` as build backend, because its editable installs work with a package folder that has the same name as its parent (`monitor/monitor`). `requirements.txt` pins all packages, including indirect ones.

## Risks / Trade-offs

- **[Reading `smaps_rollup` holds up the panel's memory calls for 2 to 3 ms]** → Acceptable at 1 s. The README advises against 100 ms for long runs.
- **[Intervals above 1 s miss stats lines, and with them frame-rate dips]** → The report gives the number of lines missed.
- **[A stalled disk delays samples]** → They are marked late, and flush times are logged.
