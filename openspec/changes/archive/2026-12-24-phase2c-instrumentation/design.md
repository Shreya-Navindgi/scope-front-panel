# Design

## Context

`docs/ARCHITECTURE.md` (sections 2.1, 3.2 and 5.4) fixes the components and their rules: stats, soak driver and leak injector live on the GUI thread, timings cross threads through atomics, and a stalled monitor must never block the GUI. This document covers what it leaves open.

## Goals / Non-Goals

**Goals:**
- The logic of each part can be tested without a window or waiting: sequence, rate, line format, live rule.
- Measuring costs a few clock reads per block, record and frame, and no locks on the worker threads.

**Non-Goals:**
- Log rotation. A 1-hour log is about 2 MB.
- Working around a reader that is slow for the whole run. It loses lines and can tell from `seq`.

## Decisions

### 1. Structure

| Part | Content |
|---|---|
| `common/Options` | Flags to a plain struct, or an error message |
| `common/Logger`, `common/Log.h` | Message handler; one category per component |
| `common/StageTimer.h` | Count, sum and maximum of durations, in atomics |
| `common/NonBlockingWriter` | Writes a whole line at once or not at all |
| `common/StatsPublisher` | Live rule, line format, destinations |
| `common/LeakInjector`, `common/ProcessMemory` | Leak by schedule; RSS and USS |
| `control/SoakDriver`, `control/SettingsLog` | Sequence and its application; old and new values |
| `common/PerformanceLog` | Once-per-second summary, warnings, memory line |

### 2. Never blocking on stdout

- If stdout is a pipe, it is opened a second time through `/proc/self/fd/1` in non-blocking mode. Setting that mode on the original would also change it for whichever program shares the pipe. A line is shorter than `PIPE_BUF` (4,096 bytes), so the kernel accepts all of it or none.
- A socket uses a non-blocking send. Terminals and files are checked for space first.
- `SIGPIPE` is ignored, so losing the reader does not end the application.
- The logger shows warnings on stderr in the same way.
- **Rejected:** a writer thread with a queue. It adds a thread on a single core, and the queue would need the same dropping rule.

### 3. Stats line

- `dropped_blocks` is a running total, so a lost line does not lose a count. `fps` and `acq_per_s` are divided by the measured period, not by a nominal second.
- The live rule starts each period with the current condition and is cleared by any settings change that breaks it. A short interruption between two lines therefore counts.
- The file is written under a temporary name and renamed. It is not flushed to disk, as it belongs in memory-backed storage such as `/dev/shm`.

### 4. Soak sequence

- `std::mt19937` with our own range reduction. The standard distributions may give different numbers on another platform.
- Eight kinds of change are equally likely: timebase, volts/div, signal type, trigger level, source, edge, mode, and Run/Stop. The random number selects among the values that differ from the current one, so every step is a real change.
- After Stop, the next change is always Run. Otherwise the panel would be stopped for about half the run, and there would be little to measure.

### 5. Leak

- Every second, the target is rate × elapsed time, and 4 KB pages are added until it is reached. Late timers therefore do not lower the rate.
- Pages come straight from the kernel (`mmap`), not from `malloc`. A small `malloc` can be served from memory the process already holds, which would hide the first part of the leak. The purpose is a known quantity.
- KB means 1,024 bytes.

### 6. Timing

| Value | Measured |
|---|---|
| Generation | Each block, both channels |
| Trigger search | Each pass over new samples, less decimation and measurement |
| Decimation, measurement | Each record, both channels |
| Frame | Time between two displayed frames, while running |
| Drawing | From the start of sync to the end of rendering, without the wait for vsync |

The reader takes each value with an atomic exchange. A duration added at that very moment can have its count in one second and its sum in the next, which does not matter for a summary.

A block counts as late if generation starts it more than one block (4.096 ms) after its due time. This is the only form an overrun can take before blocks are dropped.

### 7. Logger

- Each line is one `write()`, so a crash loses nothing already logged. A mutex keeps lines whole.
- The thread name is the one the operating system shows, so it matches the monitor's per-thread CPU figures.
- An existing log is renamed to `<name>.previous`.
- The memory line reads `/proc/self/smaps_rollup`. USS is private clean plus private dirty memory. The dirty part is also logged, because private clean library pages leave USS as soon as another process loads the same library. Its cost is measured before deciding that it may stay on the GUI thread.

## Risks / Trade-offs

- **[Logging changes what is measured]** → One line per second, and the cost of the memory read is checked.
- **[The log file is on a slow disk and stalls the GUI]** → One short write per second goes to the page cache. Use `--log` to choose a faster place.
- **[USS also grows during warm-up, so a short check cannot separate it from the leak exactly]** → The 3-minute check starts after one minute and is compared with the logged leaked total and, if they differ, with a run without a leak.
