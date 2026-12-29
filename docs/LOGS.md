# Logs

Short excerpts from the logs of the normal 1-hour run, with an explanation of each. The full files are [app.log](../runs/run1-normal/app.log) (6,166 lines) and [monitor.log](../runs/run1-normal/monitor.log) (384 lines).

Every line has a time in UTC, a level (`INFO`, `WARN` or `ERROR`) and a message. Lines of the panel also name the part of the program (such as `scope.memory`) and, in square brackets, the thread. Nothing is logged for single samples or frames, so that logging does not change what is measured.

**The clock can jump.** Under WSL2 the wall clock runs ahead in jumps, so two lines can seem further apart than they were. Durations inside the lines are measured with a steady clock and are correct.

## Panel: `app.log`

### Start-up

The version, process, exact command and options, so that a log can always be matched to its run.

```text
2026-12-26T15:44:42.216Z INFO  scope.startup [scope-panel] scope-panel 0.1.0 | process: 261163 | command: /home/shreya_navindgi/build/scope/app/scope-panel --soak --seed 42 --log runs/run1-normal/app.log
2026-12-26T15:44:42.218Z INFO  scope.startup [scope-panel] glitch: off | soak: on, seed 42 | leak: off | stats: stdout
```

The Qt version, platform plugin and screen. The panel's timing and memory depend on all three.

```text
2026-12-26T15:44:42.219Z INFO  scope.startup [scope-panel] Qt 6.8.3 | platform plugin: wayland
2026-12-26T15:44:42.220Z INFO  scope.startup [scope-panel] screen: 1920x1200, scale 1.00, 60.0 Hz
```

What really draws the picture. A run counts only if the renderer is the GPU (`D3D12`) and not software (`llvmpipe`).

```text
2026-12-26T15:44:44.098Z INFO  scope.startup [QSGRenderThread] scene-graph backend: default | graphics API: OpenGL | render loop: threaded
2026-12-26T15:44:44.099Z INFO  scope.startup [QSGRenderThread] GL renderer: D3D12 (Intel(R) Graphics) | version: 4.6 (Compatibility Profile) Mesa 25.2.8-0ubuntu0.24.04.5
```

### Buffers and record sizes

Every buffer is allocated at start-up. The total is the same 16.8 MB for the whole run, however long it is.

```text
2026-12-26T15:44:42.221Z INFO  scope.startup [scope-panel] buffer: ring buffers, 16777216 bytes
2026-12-26T15:44:42.222Z INFO  scope.startup [scope-panel] buffer: display frames, 38720 bytes
2026-12-26T15:44:42.232Z INFO  scope.startup [scope-panel] buffer total: 17645188 bytes, fixed while the app runs
```

How many samples one screen holds at a timebase, and how many points are left after decimation. The first is the fastest timebase, the last the slowest.

```text
2026-12-26T15:44:42.233Z INFO  scope.startup [scope-panel] record at 10 us/div: 100 samples -> 100 points per channel
2026-12-26T15:44:42.246Z INFO  scope.startup [scope-panel] record at 1000 us/div: 10000 samples -> 1600 points per channel
2026-12-26T15:44:42.251Z INFO  scope.startup [scope-panel] record at 100000 us/div: 1000000 samples -> 1600 points per channel
```

How the cost of each step grows with the record length.

```text
2026-12-26T15:44:42.252Z INFO  scope.startup [scope-panel] complexity: generation and trigger search O(1) per sample; decimation O(n) and measurement O(n), two passes, in the record length; memory O(1)
```

### Settings changes

Each soak change gives two lines: the old and new value, and the number of the change with the time since the one before.

```text
2026-12-26T15:44:53.285Z INFO  scope.settings [scope-panel] CH2 signal: Square -> Sine
2026-12-26T15:44:53.286Z INFO  scope.soak [scope-panel] change 2 after 4887 ms: CH2 signal Sine
2026-12-26T15:44:59.173Z INFO  scope.settings [scope-panel] CH1 signal: Sine -> Noisy
2026-12-26T15:44:59.175Z INFO  scope.soak [scope-panel] change 4 after 3047 ms: CH1 signal Noisy
```

### Timing summary, once per second

For each stage: how often it ran in that second, and its average and longest time in microseconds. The last part gives samples in and points out.

```text
2026-12-26T15:44:49.999Z INFO  scope.performance [scope-panel] generate 245x avg 42 max 164 us; search 245x avg 5 max 49 us; decimate 59x avg 18 max 60 us; measure 4x avg 80 max 84 us; frame 61x avg 16474 max 17511 us; draw 61x avg 120 max 337 us; last record 10000 -> 1600 points
```

Read from left to right: 245 blocks were generated, 59 records were decimated for display, 4 were measured, and 61 frames were shown, on average 16.5 ms apart. `generate`, `search`, `decimate` and `measure` are work. `frame` is the time between two frames and is mostly waiting for the display.

### Memory, every 10 seconds

RSS counts all memory in use, USS only what no other program shares. "Of which written" is the part of USS that the panel has written to, where a leak would show. The end of the line is the cost of reading these numbers.

```text
2026-12-26T15:44:53.501Z INFO  scope.memory [scope-panel] RSS 219180 KB, USS 163708 KB, of which written 76652 KB (read in 2.4 ms)
2026-12-26T16:46:00.078Z INFO  scope.memory [scope-panel] RSS 220136 KB, USS 164664 KB, of which written 77608 KB (read in 2.6 ms)
```

These lines are from about 10 seconds after the start and from the end of the run. Between them, USS rose by 956 KB. Most of that came in the first minute. See [Memory](PERFORMANCE.md#memory).

### Warning: late block

The generator started 4 blocks more than 4.096 ms late in this second. This is the longest delay of run 1. No samples were lost ([why](PERFORMANCE.md#late-block-warnings)).

```text
2026-12-26T16:26:31.518Z WARN  scope.signal [scope-panel] 4 blocks generated more than one block late, at worst 18.9 ms
```

## Monitor: `monitor.log`

### Configuration and target

The settings of the run, the cost of one sample, and the process being watched.

```text
2026-12-26T15:44:42.061Z INFO    configuration: duration_s: 3600 | interval_s: 1 | warmup_s: 300 | leak_threshold_kb_min: 20
2026-12-26T15:44:42.062Z INFO    cost per sample: O(threads + mapped pages) in time; the monitor's memory is O(1) in the run length
2026-12-26T15:44:42.069Z INFO    launched PID 261163 | stats: stdout
2026-12-26T15:44:51.913Z INFO    target: PID 261163 | command: /home/shreya_navindgi/build/scope/app/scope-panel --soak --seed 42 --log runs/run1-normal/app.log | Qt: 6.8.3
```

### Sample timing

One line about every 10 seconds, when the data is written to disk. It gives the time the writing took, and the samples taken, late and missed since the start.

```text
2026-12-26T15:44:51.867Z INFO    flushed in 2.5 ms: 10 samples, 0 late, 0 missed
2026-12-26T16:45:56.446Z INFO    flushed in 4.7 ms: 3588 samples, 0 late, 0 missed
```

### End of the run

Why the run ended, how complete it is, what the monitor itself cost, and the verdict.

```text
2026-12-26T16:46:09.670Z INFO    Planned duration reached; app stopped by the monitor
2026-12-26T16:46:09.724Z INFO    sampling done: 3600 samples, 0 late, 0 missed | own CPU 0.47% of one core, own memory 14.4 MB, peak 14.4 MB
2026-12-26T16:46:11.671Z INFO    report written: PASS, USS +2.1 KB/min (limit 20), 3600 samples
```

## What does not appear in this run

Some messages exist for problems that did not occur here:

- **Panel:** dropped blocks, QML warnings, and stats lines that could not be delivered.
- **Monitor:** late samples, gaps, and the exit code or signal of a panel that ended by itself. All of these are also listed under Events in the report.

## Finding lines

```bash
grep -E ' (WARN|ERROR)' runs/run1-normal/app.log     # problems
grep scope.soak runs/run1-normal/app.log             # every change made by the soak mode
grep scope.memory runs/run1-normal/app.log           # memory over time
```
