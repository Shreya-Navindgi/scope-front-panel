# Performance

Results of two 1-hour runs of the front panel on the development PC, recorded on 26 December 2026 with the project's own [monitor](ARCHITECTURE.md#56-monitor). Both used the same repeatable sequence of settings changes (`--soak --seed 42`). The second run also leaked memory on purpose, to show that the monitor detects a leak.

| | Run 1: normal | Run 2: leak of 50 KB/min |
|---|---:|---:|
| **Memory verdict** (limit 20 KB/min) | **PASS** | **FAIL**, as intended |
| Memory growth after warm-up (USS) | +2.1 KB/min | +52.6 KB/min |
| Mean CPU, % of one core | 19.3% | 19.5% |
| Live seconds with at least 30 fps (target 99%) | 1,879 of 1,879 | 1,883 of 1,883 |
| Lowest frame rate in a live second | 57.0 fps | 55.2 fps |
| Dropped sample blocks | 0 | 0 |
| Monitor samples: taken / late / missed | 3,600 / 0 / 0 | 3,600 / 0 / 0 |
| Data | [folder](../runs/run1-normal/), [charts](../runs/run1-normal/charts.png) | [folder](../runs/run2-leak/), [charts](../runs/run2-leak/charts.png) |

These are PC results. They do not show how much CPU the Cortex-A8 target will need ([limitations](ARCHITECTURE.md#10-limitations)).

**Units:** 100% CPU is one core. 1 KB is 1,024 bytes and 1 MB is 1,048,576 bytes. Times are minutes:seconds since the start of monitoring.

## Test setup

- **PC:** Intel Core 5 315, 6 cores visible to Linux, 7,662 MB RAM
- **Software:** Ubuntu 24.04.5 under WSL2 (kernel 6.18.58.1), Qt 6.8.3, Python 3.12.3
- **Graphics:** D3D12 (Intel Graphics)
- **Sampling:** once per second for 60 minutes. The first 5 minutes are warm-up and do not count towards the memory verdict.
- **Window frame off:** `QT_WAYLAND_DISABLE_WINDOWDECORATION=1` avoids a one-time 1.6 MB memory step from Qt's window frame, which could cause a false FAIL.

The [README](../README.md#run) has the commands. Each run folder has the exact one in `command.txt`.

## Memory

USS is memory that only the panel uses. The verdict is based on it. Private dirty memory is the part of USS that the panel has written to, and serves as a cross-check.

| MB | Start (0:00) | After warm-up (5:00) | Peak | End (59:59) | Growth after warm-up |
|---|---:|---:|---:|---:|---:|
| Run 1, USS | 3.5 | 160.7 | 160.9 | 160.8 | +2.1 KB/min |
| Run 1, private dirty | 0.6 | 75.6 | 75.9 | 75.8 | +2.1 KB/min |
| Run 2, USS | 3.7 | 160.4 | 163.3 | 163.3 | +52.6 KB/min |
| Run 2, private dirty | 0.8 | 75.5 | 78.4 | 78.4 | +52.6 KB/min |

The values at 0:00 were taken before the panel had loaded, so the comparison that matters is 5:00 to 59:59. The peak is the one at the time of highest USS. Growth is the slope of a straight line fitted to all samples after warm-up.

- **Run 1:** USS moved up and down in small steps and stayed between 160.6 and 160.9 MB for 55 minutes. The largest single step was −128 KB.
- **Run 2:** the measured growth is 5% above the injected 50 KB/min, within the ±20% allowed. Run 1's own +2.1 KB/min accounts for most of the difference.

## CPU

| Process CPU, % of one core | Run 1 | Run 2 |
|---|---:|---:|
| Mean | 19.3% | 19.5% |
| 95th percentile | 27.0% | 27.0% |
| Maximum, at 0:01 during start-up | 87.4% | 84.6% |
| Second sample, at 0:02 | 51.0% | 56.0% |
| Maximum after the first 5 seconds | 32.0% | 32.0% |

**Start-up spike.** The maximum is the first CPU sample of each run, while the panel loads Qt and its screen. Almost all of it is the main thread. By 0:05, CPU use was down to about 15%, and it never exceeded 32% again.

**Two levels.** While running, the panel used either about 14% or about 25%, for minutes at a time. The settings are not the cause: both levels occur at every timebase, and the two runs switched at different times despite the same sequence of changes. Generating one block of samples, which is the same work each time, also took about 41 µs at the low level and 72 µs at the high one. This suggests that the PC ran the same work at different speeds, but the cause has not been proven.

### CPU per thread

| Thread | Work | Run 1 mean | Run 1 max | Run 2 mean | Run 2 max |
|---|---|---:|---:|---:|---:|
| `QSGRenderThread` | Drawing | 11.3% | 29.0% | 11.4% | 22.0% |
| `SignalGen` | Generating samples | 2.4% | 6.0% | 2.4% | 5.0% |
| `WaylandEventThr` | Qt's connection to the desktop | 2.4% | 6.0% | 2.4% | 6.0% |
| `scope-panel` | Screen logic, settings, stats | 2.0% | 83.4% | 2.0% | 82.6% |
| `Acquisition` | Trigger, decimation, measurements | 1.3% | 5.0% | 1.3% | 5.0% |

Drawing takes more than half of the CPU time. The maximum of `scope-panel` is the start-up spike; after the first 5 seconds it stayed at or below 6%.

## Frame rate

A second is **live** if the panel ran at 2 ms/div or faster for all of it. The target is at least 30 fps in 99% of live seconds. The other seconds do not count: the panel was stopped, at a slower timebase, or changing between these states.

| Frame rate in live seconds | Run 1 | Run 2 |
|---|---:|---:|
| Live seconds | 1,879 | 1,883 |
| With at least 30 fps | 1,879 (100%) | 1,883 (100%) |
| Minimum | 57.0 fps | 55.2 fps |
| Mean | 59.7 fps | 59.7 fps |

## Cost of the monitor

| | Run 1 | Run 2 | Target |
|---|---:|---:|---:|
| CPU while sampling, % of one core | 0.47% | 0.49% | below 2% |
| Memory (USS), start | 14.2 MB | 14.2 MB | |
| Memory (USS), end and peak | 14.4 MB | 14.4 MB | |

## Late-block warnings

The signal generator produces a block of 4,096 samples every 4.096 ms. The panel logs a warning for each second in which at least one block started more than 4.096 ms late.

| From `app.log` | Run 1 | Run 2 |
|---|---:|---:|
| Warnings | 71 | 43 |
| Late blocks, of about 878,000 | 99 (0.011%) | 80 (0.009%) |
| Longest delay | 18.9 ms | 23.9 ms |
| Dropped blocks | 0 | 0 |

**Why no blocks were dropped.** A late block is not a lost block:

- **The generator catches up.** Due times are counted from the start of the run. After a delay, the generator produces the waiting blocks one after another, at well under 0.1 ms each on average, and is back on schedule.
- **The buffer has room.** A block is dropped only if the ring buffer is full because the acquisition thread has fallen behind. Even while the longest record is being held, the buffer has room for another 1.1 s of samples. The longest delay, 23.9 ms, is about 2% of that.

The longest delay in run 2 came about 3 seconds after the start, with 19 late blocks in one second. The rest were spread over the run. The likely cause is that neither WSL2 nor Windows guarantees when a thread gets to run, but this was not traced.

## Conclusions

- In one hour of constant settings changes, the panel showed no significant memory growth.
- The monitor detected a leak of 50 KB/min and measured it about 5% too high.
- The panel stayed above 55 fps in every live second and lost no samples.
- CPU use on the target is still open and has to be measured there.
