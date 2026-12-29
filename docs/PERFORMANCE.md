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

![CPU, threads, memory and frame rate of run 1 over one hour](../runs/run1-normal/charts.png)

*Run 1. In the enlarged USS chart, memory moves in small steps around an almost level line.*

![CPU, threads, memory and frame rate of run 2 over one hour](../runs/run2-leak/charts.png)

*Run 2. The same steps appear, on a line that climbs steadily.*

### Why the limit is 20 KB/min

**It was set before the runs.** 20 KB/min is the value in the task's example command. It became the monitor's default in phase 3 and was never changed, not even when a trial without a leak failed because of the 1.6 MB window-frame step. That step was traced and removed instead.

**What normal memory looks like in run 1:**

- **Warm-up:** USS reached 159.7 MB within 2 seconds, while the panel loaded. It rose by about 0.6 MB more at 0:40 and was level from 1:00. Leaving out 5 minutes is therefore more than enough.
- **After warm-up:** USS stayed within a band of 292 KB. It rises in small amounts and falls back in steps of up to 128 KB, as the memory allocator returns unused pages.
- **No steady growth:** fitted separately, the first half of the measured time gives −0.5 KB/min and the second half −2.3 KB/min. The +2.1 KB/min of the whole run comes from steps in between and not from a constant climb.

**What that means for the limit:**

| | KB/min |
|---|---:|
| Growth measured in run 1 | 2.1 |
| Most that movement within a 292 KB band can add to a 55-minute fit (1.5 × 292 ÷ 55) | 8.0 |
| **Limit** | **20** |
| Growth measured in run 2 | 52.6 |

The limit is 2.5 times the most that normal movement can add, so a false FAIL is unlikely. It is also well below the leak to be found. The verdicts do not depend on the exact value: any limit from 9 to 50 KB/min would have given the same two results.

**What the limit cannot do:**

- **It is meant for long runs.** Over 10 minutes, the same small steps weigh more. Fits over 10-minute windows of run 1 range from −18 to +29 KB/min, and 5 of 46 are above 20. Over 20 minutes, the range is −8 to +10 and none is.
- **A PASS does not prove that there is no leak.** Leaks above about 28 KB/min (20 + 8) are always found. Between about 12 and 28 KB/min it depends on the steps, and smaller leaks pass. A leak of 20 KB/min would add 28 MB per day and use up the 264 MB left free in the [memory budget](ARCHITECTURE.md#6-memory-budget) in about 9 days. Instruments that run for weeks need a longer test.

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

- **Drawing** takes more than half of the CPU time, because the panel draws 60 frames per second while running, whether or not the signal has changed.
- **`SignalGen`** creates 2,000,000 samples per second at every timebase. In a real instrument, hardware would do this.
- **`WaylandEventThr`** exists only on a Wayland desktop and not on the target.

The maximum of `scope-panel` is the start-up spike; after the first 5 seconds it stayed at or below 6%.

### CPU by timebase

Mean CPU in run 1 for seconds in which the settings did not change, shown separately for the two levels described above:

| Timebase | Panel, low level | Panel, high level | `Acquisition`, low | `Acquisition`, high |
|---|---:|---:|---:|---:|
| 10 µs/div | 13.7% | 23.9% | 0.4% | 0.9% |
| 1 ms/div | 13.9% | 24.3% | 0.6% | 1.3% |
| 10 ms/div | 14.4% | 25.1% | 1.0% | 2.1% |
| 100 ms/div | 14.4% | 25.9% | 1.4% | 3.0% |

The timebase makes little difference. Only `Acquisition` changes clearly: it uses about three times as much at slow timebases, because every sample then belongs to a record that is decimated and measured. At fast timebases most samples are only checked for a trigger. Drawing and generation cost the same everywhere. While stopped, the panel used about 7% on average. Signal generation continues, but hardly any frames are drawn.

## Frame rate

A second is **live** if the panel ran at 2 ms/div or faster for all of it. The target is at least 30 fps in 99% of live seconds. The other seconds do not count: the panel was stopped, at a slower timebase, or changing between these states.

| Frame rate in live seconds | Run 1 | Run 2 |
|---|---:|---:|
| Live seconds | 1,879 | 1,883 |
| With at least 30 fps | 1,879 (100%) | 1,883 (100%) |
| Minimum | 57.0 fps | 55.2 fps |
| Mean | 59.7 fps | 59.7 fps |

**Dips:** no live second fell below 30 fps in either run, so there is none to explain. Seconds below 30 fps do occur outside live seconds, when the panel is stopped or started within that second.

**Earlier runs did have dips.** In the [20-minute run](../runs/no-leak-20min/), 99.4% of live seconds had at least 30 fps, and the [10-minute trial](../runs/trial-10min/) had one second at 26 fps. In both, the display stood still for about 0.8 s while the panel's CPU use fell and no samples were lost. The panel was waiting and not overloaded. The cause is probably WSL2's display, but this is not proven.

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

## Fit on the target

The target has one Cortex-A8 core at 1 GHz and 512 MB of RAM. Nothing has been measured on it, so this section is a judgement and not a result.

### Memory: expected to fit

| Whole system, MB | Budget | With the PC's memory use |
|---|---:|---:|
| Panel | 136.9 | 185.6 |
| Framebuffers, Linux and services, monitor | 110.9 | 110.9 |
| **Total of 512 MB** | **248 (48%)** | **297 (58%)** |

The second column uses the panel's memory at the end of run 1 (PSS), with its large desktop graphics driver. Even then, 215 MB stay free.

A short extra check on the PC suggests that the driver is the largest part. With Qt's software renderer, which loads no OpenGL driver, the panel used 63 MB (PSS) instead of about 200 MB. That mode does not draw the waveform, so it shows only the size of the rest. How much the target's own driver needs is unknown.

The amount does not grow with time or timebase: all buffers are allocated at start-up, and run 1 shows no steady growth.

### CPU: at risk

A Cortex-A8 is much slower than the PC, but how much slower for this program is not known. The question can be turned round: how much slower may it be before one core is full? This uses run 1 at 100 ms/div, the busiest timebase, without the Wayland thread:

| | PC, low level | PC, high level |
|---|---:|---:|
| All threads | 12.6% | 22.8% |
| The target may be slower by at most | **7.9 times** | **4.4 times** |
| Without the drawing thread | 4.5% | 8.2% |
| The target may be slower by at most | **22 times** | **12 times** |

- **At 60 fps, drawing decides.** A 1 GHz Cortex-A8 is expected to be more than 8 times slower than a current PC core. If drawing slowed down by the same factor, the panel would not fit at 60 fps. Drawing does not transfer directly, though: on the PC, every OpenGL call is translated for Windows, which costs CPU time that the target does not spend. Its own driver has a cost that is not known.
- **Signal processing should fit, but not with certainty.** Generation, trigger search, decimation and measurement together take 2 to 4% of a PC core at 100 ms/div. The [estimate for the target](ARCHITECTURE.md#7-data-rates) of 15% assumes that the target is only 4 to 7 times slower. It may be too optimistic.
- **The total estimate of 48% is therefore a goal and not a finding.**

**If the CPU is too busy on the board,** these steps help, in this order:

1. Draw 30 frames per second instead of 60. This halves the largest part, but leaves no margin above the 30 fps target.
2. Measure less often than 5 times per second.
3. Use the processor's vector unit (NEON) for generation, decimation and measurement.

In a real instrument, the `SignalGen` thread would also disappear.

**What limits this reasoning:** the PC has six cores, so threads did not compete as they would on one core. The optional third run, with the panel tied to one core, was not done. It would show the effect of sharing a core, but not the speed of a Cortex-A8. [DEPLOYMENT.md](DEPLOYMENT.md#first-checks-on-the-board) lists what to check first on a board.

## All target metrics

| Metric from the task | Target | Result | |
|---|---|---|---|
| Frame rate in live seconds | At least 30 fps in 99% | 100% in both runs | Met |
| Measurement accuracy, clean sine and square | ±1% | Every preset frequency and timebase with two or more periods, in `tst_measurements` | Met |
| Glitch visibility | Every spike, at every timebase | `tst_decimator`, and screenshots at the [fastest](screenshots/fastest-10us-glitch.png) and [slowest](screenshots/slowest-100ms-glitch.png) timebase | Met for captured spikes ([limit](ARCHITECTURE.md#43-decimation)) |
| Run 1 memory growth | Below the limit of 20 KB/min | +2.1 KB/min | Met |
| Run 2 leak detection | FAIL, within ±20% of 50 KB/min | FAIL, +52.6 KB/min (+5%) | Met |
| Samples in 60 minutes | 3,600 ± 1, no gaps | 3,600 in both runs, no gaps | Met |
| Monitor overhead | Below 2% of one core, memory flat | 0.47% and 0.49%, 14.4 MB | Met |
| Crashes and unhandled errors | 0 | 0 in all four recorded runs | Met |
| Unit tests from a clean clone | All pass | 17 of 17 app tests, 82 of 82 monitor tests, 3 of 3 ThreadSanitizer tests | Met |

The clean-clone check was done on 28 December 2026 with commit `b71745b` from GitHub. It used a new folder in `/tmp`, an empty home folder containing only Qt, and the commands from the [README](../README.md#build-and-run-the-tests). The Ubuntu packages and Qt were already installed on the PC, so installing them was not repeated.

## Conclusions

- In one hour of constant settings changes, the panel showed no significant memory growth.
- The monitor detected a leak of 50 KB/min and measured it about 5% too high.
- The panel stayed above 55 fps in every live second and lost no samples.
- On the target, memory is expected to fit. CPU use is at risk and has to be measured there.
