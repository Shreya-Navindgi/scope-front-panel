# Architecture

Design of the real-time oscilloscope front panel and its CPU and memory monitor. The signal core (sections 3.3 and 4), the display (5.1 to 5.3), the settings, the stats output, the soak and leak test modes, the logger, the application and the monitor are built and tested. The results of the 1-hour runs are in [PERFORMANCE.md](PERFORMANCE.md). Buffer sizes and data rates below are calculated, while CPU and target memory figures are estimates and are labelled that way.

The diagrams are in [DIAGRAMS.md](DIAGRAMS.md).

**In short**

- Four threads matter: a signal generator, an acquisition worker, the GUI and Qt's render thread. The GUI never waits for signal processing.
- Samples cross threads through lock-free ring buffers. Everything else crosses through a three-slot "latest value" buffer.
- The app's own buffers take 16.9 MB. The whole system is budgeted at about 248 MB of 512 MB.
- 2,000,000 samples/s come in. At most 192,000 points/s go to the GPU.

## 1. Platforms

| | Target | Development |
|---|---|---|
| CPU | 1 × Cortex-A8, 1 GHz | 6 cores (WSL2) |
| RAM | 512 MB, shared with the OS | 7.6 GB |
| Graphics | OpenGL ES 2.0 | WSLg, rendering through D3D12 on Intel graphics |
| Display | 800 × 480, touch | Fixed 800 × 480 window |
| Platform plugin | EGLFS: full screen, no window manager | xcb or wayland |
| Software | Embedded Linux, Qt 6 | Ubuntu 24.04, Qt 6.8.3, Python 3.12, psutil 7.2.2 |

Three facts shape the design:

1. **One core.** Extra threads add no throughput. A thread is justified only if it keeps something else from being blocked.
2. **Data far exceeds pixels.** The slowest timebase has 1,000,000 samples per channel for 800 pixel columns.
3. **Memory growth is the failure we are testing for.** Buffers are allocated and written at start-up, so normal behaviour does not look like a leak.

## 2. Components

"Record" means the samples shown on one screen: 10 divisions × timebase × 1,000,000 samples/s.

### 2.1 Front panel app (C++17 / QML)

| Component | Input | Processing | Output |
|---|---|---|---|
| Signal generator | Generator settings, monotonic clock | Every 4,096 samples (4.096 ms), writes sine, square or noisy sine for both channels straight into the ring buffers. Adds the `--glitch` spike to channel 1 once per 1,000,000 samples | Sample blocks (float32 volts); dropped-block count |
| Ring buffers (one per channel) | Sample blocks | Fixed 2,097,152-sample storage; tracks what is written and what is released | Contiguous read-only spans |
| Acquisition | Samples, trigger settings, Run/Stop | Edge search with hysteresis, Auto timeout, record capture centred on the trigger | Record (positions in the ring, no copy); state; acquisitions count |
| Decimator | One record per channel | Min/max per pixel column, or a direct copy for short records. O(n) in record length | Up to 1,600 points per channel, in volts |
| Measurements | The same full-resolution record, at most 5 times per second | Vpp, Vrms and frequency. O(n), two passes | Values, or "not valid" (shown as `---`) |
| Latest-frame hand-off | Decimated frame | Swaps one of three fixed slots; never waits | Newest complete frame |
| Waveform item (custom `QQuickItem`) | Newest frame, V/div, trigger level | Converts volts to pixels, fills scene-graph geometry; draws graticule and trigger marker | Vertices for the GPU |
| Settings model (C++) | QML controls, soak driver | Validates, applies 1-2-5 steps, bumps a revision number | Properties and signals for QML; settings snapshots for the workers |
| QML UI | Settings, measurements, stats | Layout, touch controls, readouts. No signal processing | User changes to the settings model |
| Frame counter | `QQuickWindow::frameSwapped` | Atomic increment | Frames since last read |
| Stats publisher | Frame counter, acquisition counters, settings | Once per second, formats one line | stdout or status file; per-second log summary |
| Soak driver (`--soak --seed`) | Seed | Seeded random setting change every 2–5 s; always Run after Stop | Changes to the settings model, each logged |
| Leak injector (`--inject-leak`) | KB per minute | Takes 4 KB pages from the kernel on schedule, writes to them, never frees | Deliberate memory growth |
| Logger | Qt log messages, QML warnings | Adds timestamp, level, category and thread name | Log file; warnings also on stderr |

### 2.2 Resource monitor (Python + psutil)

| Component | Input | Processing | Output |
|---|---|---|---|
| Attach / launch | `--pid`, `--name` or `-- command` | Finds or starts the app; verifies identity by PID **and** start time; stops an app that it started | Process handle, stats source, exit code or signal |
| Sampler | Monotonic clock, interval | Wakes at `t0 + k × interval`; never `now + interval` | Sample ticks; late and gap events |
| OS counters | `/proc`, psutil | CPU % from time deltas; RSS, USS, PSS, private dirty; thread names; open files; system CPU and memory | One sample row, one row per thread |
| Stats reader | App stats line | Parses JSON; blank if the sequence number has not changed for 2.5 s | fps, live, state, timebase |
| CSV writer | Rows | Appends; flushes at least every 10 s | `samples.csv`, `threads.csv` |
| Live view | Newest row, 60 s history | Redraws the console from a fixed-length queue; skipped if output is not a terminal | Current values and trend |
| Report | CSV files after the run | Statistics, straight-line fit of USS after warm-up, plots | HTML report with PASS/FAIL |

## 3. Threading model

### 3.1 Threads

| Thread | Work | Why it exists |
|---|---|---|
| `SignalGen` | Generates both channels, paced to real time | Stands in for acquisition hardware, which does not pause while the CPU is busy |
| `Acquisition` (nice +5) | Trigger, decimation, measurements | Keeps long records off the GUI thread. Lower priority, so generation and drawing go first |
| `scope-panel` (GUI) | QML, touch, settings, stats | Qt's main thread |
| `QSGRenderThread` | Scene-graph drawing and vsync | Created by Qt; keeps the wait for vsync off the GUI thread |

Trigger, decimation and measurement share one thread because they run in sequence on the same record. Splitting them would add context switches but no speed on one core. A single worker for everything would let a long record stall generation.

Both workers are named through `QThread::setObjectName`, so the monitor can report CPU by thread name.

The monitor is a separate process with a single thread.

### 3.2 Which thread owns each object

| Object | Owner | Access from other threads |
|---|---|---|
| Signal generator, sine and noise tables | `SignalGen` | None |
| Ring buffers | Shared by rule: free space belongs to `SignalGen`, unreleased samples to `Acquisition` | Atomic indexes only |
| Acquisition (trigger), decimator, measurements | `Acquisition` | None |
| Latest-frame hand-off and other triple buffers | Shared by rule: one slot each for writer and reader, one in between | Atomic exchange only |
| Settings model, soak driver, leak injector, stats publisher, QML UI | GUI | None; workers receive settings snapshots |
| Waveform item | GUI | Render thread reads it during sync, while the GUI is blocked |
| Scene-graph nodes and vertices | Render | None |
| Frame counter | Shared by rule: one atomic. Render thread adds, GUI thread reads | Atomic only |
| Logger | Shared by rule: protected by a mutex | Workers log only rare errors; their timings go through atomics |
| All monitor components | Monitor's single thread | None |

Shutdown order: stop `SignalGen`, wake and stop `Acquisition`, join both, then destroy the QML engine and the buffers.

### 3.3 How data crosses threads

| Data | From → to | Mechanism |
|---|---|---|
| Samples | `SignalGen` → `Acquisition` | Lock-free single-producer/single-consumer ring buffer, one per channel |
| "Block ready" wake-up | `SignalGen` → `Acquisition` | Semaphore; carries no data |
| Display frame | `Acquisition` → render thread | Triple buffer, read during sync |
| Measurements | `Acquisition` → GUI | Triple buffer, read every 200 ms |
| Settings | GUI → `SignalGen` and `Acquisition` | One triple buffer per worker |
| Counters and timings | Workers, render thread → GUI | Single atomics |

**Ring buffer**

- **Size:** 2²¹ = 2,097,152 samples per channel. The longest record is 1,000,000 samples. A ring of 2²⁰ would leave 49 ms of slack; 2²¹ leaves 1.1 s.
- **Why it is safe without locks:** the producer writes only free space, and the consumer releases samples only when finished. Records are read in place, with no 8 MB copy.
- **Blocks** are 4,096 samples (4.096 ms). They divide the capacity exactly, so no block straddles the wrap point.
- **Indexes** are free-running unsigned 32-bit counters. They wrap after 71.6 minutes, longer than a soak run, so a unit test must start them near the wrap.
- **When full,** the block is dropped for both channels, which keeps them aligned, and it is counted. No record spans the break.
- **Rejected:** a mutex (a low-priority holder could delay the producer); overwriting the oldest data (it could change while being read); queued signals carrying samples (memory allocation 244 times per second).

**Triple buffer ("latest value")**

- The writer owns one slot, the reader owns one, and an atomic exchange swaps the third. Neither waits. The reader always gets a complete value, and older ones are skipped, which is right for a display.
- **Rejected:** a mutex with double buffering (on one core, the render thread could wait for a descheduled worker); queued signals (they pile up when the GUI is slow).

### 3.4 GUI thread and render thread

| GUI thread | Render thread |
|---|---|
| Touch events, QML bindings, animations | `updatePaintNode()`: takes the newest frame, fills vertices |
| Settings model, soak driver, leak injector | Uploads geometry, issues draw calls |
| Reads measurements, updates readouts | Swaps buffers, waits for vsync |
| While running, requests each next frame | Emits `frameSwapped`, which increments the frame counter |
| Once per second: stats line and log summary | |

The GUI is blocked only during **sync**, while `updatePaintNode()` runs. That work is limited to converting at most 3,200 points from volts to pixels.

The app requests the threaded render loop (`QSG_RENDER_LOOP=threaded`) and logs the loop in use, because Qt may pick another one for some drivers.

## 4. Signal path

### 4.1 Signal generator

- Frequencies are 1-2-5 presets from 10 Hz to 100 kHz. Each has an even, whole number of samples per period, so sine peaks and square edges land exactly on samples and the phase never drifts.
- Amplitude means peak: Vpp = 2 × amplitude.
- Samples are float32. 16-bit integers would save 8 MB, but would need per-channel scaling to cover 10 mV signals and 30 V spikes.

### 4.2 Trigger

- The trigger point is at the screen centre.
- While armed, **every** sample is checked. Hysteresis of 0.1 division stops noise from firing twice on one edge.
- After a trigger, hold-off lasts for one record or 16.7 ms, whichever is longer. Records never overlap, so decimation never handles more than the 2,000,000 samples/s that arrive.
- The 100 ms Auto timeout is counted as 100,000 samples, so it can be tested without a clock.
- Changing the timebase or trigger drops any partial record and restarts the search.
- Stop keeps the last complete frame on screen.

### 4.3 Decimation

- The plot is 800 × 400 px, giving 10 × 8 divisions of 80 × 50 px. Controls use the remaining 80 px strip, and readouts overlay the plot.
- **More than 1,600 samples:** each of the 800 columns keeps its minimum and maximum. Every sample belongs to exactly one column, so a spike cannot be lost.
- **1,600 samples or fewer:** every sample is drawn. At 10 µs/div that is 100 points.
- Minimum and maximum are kept in the order they occurred and joined as one line, which avoids gaps at square-wave edges.
- **Rejected:** taking every n-th sample and averaging (both hide glitches); LTTB (does not guarantee extremes).

**Glitch limit.** Decimation never hides a captured spike, but it cannot show one that was not captured. At 10 µs/div the screen covers only 100 µs, so a once-per-second spike is rarely in view. Setting the trigger level between the signal peak and the spike, in Normal mode, captures it.

### 4.4 Measurements

Measurements use the full-resolution record, at most 5 times per second. Readouts show `---` when the record has fewer than two periods.

| Source of error | Size | How it is avoided |
|---|---|---|
| Vrms over a partial period | Up to 3.6% | Calculate over whole periods |
| Sine peak falls between samples, at 10 samples per period | Vpp up to 4.9% low | Preset frequencies place samples on the peaks |
| Square edge falls between samples | Up to 2% over a 50-sample period | Preset frequencies place edges on samples |

**Accuracy limit.** The ±1% design goal applies to clean sine and square signals at the preset frequencies. Arbitrary high frequencies would need interpolation, which this design does not include.

## 5. Display and reporting

### 5.1 Rendering

- A custom `QQuickItem` draws one line strip per channel with scene-graph geometry. Lines are 1 px wide because wider ones are optional in OpenGL ES 2.0.
- V/div changes still work in Stop, because frames hold volts and not pixels. After a timebase change, the old frame is stretched around the trigger point until a new one arrives, so the trace always matches the time/div shown.
- Text uses grey smoothing instead of subpixel smoothing, which WSLg's D3D12 driver draws in wrong colours.
- The app uses one window with in-scene popups, since EGLFS supports one full-screen window.
- **Rejected:** `QQuickPaintedItem`, which would paint on the CPU and upload a 1.28 MB texture per frame (77 MB/s at 60 fps), against at most 1.5 MB/s of vertices.

### 5.2 What "frames per second" means

Qt draws only when something changes, so a 10 Hz signal would show about 10 fps even on a healthy display. While running, the app therefore requests one frame per vsync.

| Value | Meaning |
|---|---|
| fps | `frameSwapped` count ÷ measured time. Expected near 60 in Run at every timebase; a dip means the display was late |
| acquisitions/s | How often the displayed data changed |
| fps when stopped | About 0, because no frames are requested |
| `live` | True if the app ran at ≤ 2 ms/div for the whole second. The ≥ 30 fps target applies to these seconds |

The cost is some CPU spent redrawing unchanged data. If the target cannot sustain 60 fps, the fallback is 30 Hz, which leaves no margin against the 30 fps target.

### 5.3 Fixed vertex count

Each channel always uses 1,600 vertices, and short records repeat their last point. Qt 6.8 reallocates geometry when its vertex count changes, so a constant count keeps memory fixed.

### 5.4 Stats for the monitor

- **Monitor launches the app:** one JSON line per second on stdout. No ports or clean-up.
- **Monitor attaches to a running app:** stdout is not reachable, so the app replaces a one-line status file in memory-backed storage. It never grows.
- Each line carries fps, `live`, run state, timebase, acquisitions/s, dropped blocks (a running total) and the renderer. The [README](../README.md#stats-line) lists the fields.
- Lines carry a sequence number, so stale data is recorded as missing.
- If the stdout pipe is full, the line is dropped. A stalled monitor must never block the GUI. The app opens its own non-blocking handle to the pipe, so other programs that share the pipe are not affected.
- **Rejected:** a local socket, which adds connection handling for one line per second.

### 5.5 Logging and test modes

- **Log level:** nothing is logged per sample or per frame. Threads add durations to atomic timers, and the GUI thread writes one summary per second: average and maximum for generation, trigger search, decimation, measurement, frame interval and drawing.
- **Overruns:** a block that starts more than 4.096 ms late is reported as a warning, as are dropped blocks. Lateness is the first sign that the CPU cannot keep up.
- **Memory line:** every 10 s, from `/proc/self/smaps_rollup`. Reading it takes the GUI thread 1 to 3 ms on the PC.
- **Leak:** pages come from `mmap`, not `malloc`, which could reuse memory the process already holds and hide the start of the leak. The amount follows elapsed time, so a late timer does not lower the rate.
- **Soak:** eight kinds of change are equally likely. The step after Stop is always Run, or the panel would be stopped for about half of the run.

### 5.6 Monitor

- Samples are due at `t0 + k × interval` on a monotonic clock, so delays do not accumulate. A sample more than 10% of an interval late is marked. Missed samples are recorded as gaps, never made up in a burst.
- **One wait for everything:** the single thread sleeps until the next deadline, output from the app, its exit, or a signal, whichever comes first. It needs no polling and no locks.
- **Target values come straight from `/proc`.** One read of `smaps_rollup` gives RSS, PSS, USS and private dirty memory from the same moment. psutil finds processes and supplies system values. The same files are available [on the target](DEPLOYMENT.md#collecting-the-monitors-numbers-on-the-target).
- **100% CPU means one core.** Linux counts CPU time in 10 ms ticks, so a 1-second sample resolves 1% and a 100 ms sample only 10%.
- The leak verdict uses USS, because RSS includes shared library pages. The growth rate is the slope of a least-squares line through all samples after warm-up. Less than 2 minutes of data gives no verdict.
- **USS can jump without any allocation.** When another process loads the same libraries, their pages stop being unique to the app and leave USS; they return when it exits. One extra Qt test program moved 5 MB this way. No second Qt program may start or stop during a leak run, and the private dirty part of USS, which holds the leaked pages, is the cross-check.
- Live-view history is capped at 60 s, and matplotlib is loaded only after sampling, which keeps the monitor's own memory small and constant.
- **Rejected for now:** C++. Python is quicker to test and analyse with. On the target, a small `/proc` reader will collect the same numbers.

## 6. Memory budget

**App-owned buffers** (all allocated and written at start-up, so they do not appear as growth later):

| Buffer | Calculation | Bytes |
|---|---|---:|
| Ring buffers | 2 channels × 2,097,152 samples × 4 | 16,777,216 |
| Display frames | 3 slots and their control data | 38,720 |
| Waveform vertices | 3 copies (CPU, staging, GPU) × 2 × 1,600 × 8 | 76,800 |
| Graticule and marker | Allowance | 4,096 |
| Sine table | 4,097 × 4 | 16,388 |
| Noise table | 65,536 × 4 | 262,144 |
| Measurements | 3 slots and their control data | 320 |
| Settings snapshots | 2 readers × (3 slots and control data) | 512 |
| Log and stats buffers | Allowance | 8,192 |
| Worker stacks | 2 × 256 KB | 524,288 |
| **Total** | | **17,708,676 (16.9 MB)** |

The app logs these sizes at start-up, apart from the two allowances and Qt's own vertex copies. The three vertex copies are an assumption about Qt's internals.

**Whole system against 512 MB** (1 MB = 1,048,576 bytes):

| Item | Basis | MB |
|---|---|---:|
| App-owned buffers | Calculated above | 16.9 |
| Framebuffers | 3 × 800 × 480 × 4, plus 800 × 480 × 4 depth/stencil | 5.9 |
| Qt libraries, QML engine, fonts, GL driver | *Estimate; see the PC measurement below* | 120 |
| Linux and other services | *Estimate* | 100 |
| Native monitor collector | *Estimate* | 5 |
| **Total** | **48% of 512 MB** | **247.7** |
| **Free** | | **264.3** |

If the Qt estimate is wrong by a factor of two, the total is 367.7 MB (72%), which still fits. The buffers we control are 3.3% of RAM.

**Measured on the development PC**, a few seconds after start: 190 MB in total (PSS), so about 173 MB besides our own buffers, against the estimate of 120 MB. This includes a desktop graphics driver that the target does not have, so it is not a target figure, but it is closer to the doubled estimate than to the original one. Only a measurement on the target settles it.

## 7. Data rates

**In:** 2 channels × 1,000,000 = **2,000,000 samples/s** (8 MB/s) at every timebase.

**Out:** acquisitions per second are at most min(60, 1,000,000 ÷ N), where N is samples per channel in a record.

| Timebase | N | Max acq/s | Points per channel | Distinct points/s | Vertices uploaded/s |
|---|---:|---:|---:|---:|---:|
| **10 µs/div (fastest)** | 100 | 60 | 100 | **12,000** | **192,000** (1.5 MB/s) |
| 200 µs/div | 2,000 | 60 | 1,600 | 192,000 | 192,000 |
| 1 ms/div | 10,000 | 60 | 1,600 | 192,000 | 192,000 |
| 2 ms/div | 20,000 | 50 | 1,600 | 160,000 | 160,000 |
| 10 ms/div | 100,000 | 10 | 1,600 | 32,000 | 32,000 |
| **100 ms/div (slowest)** | 1,000,000 | 1 | 1,600 | **3,200** | **3,200** (0.03 MB/s) |

Points/s cover both channels. "Uploaded" exceeds "distinct" at fast timebases because geometry is padded to 1,600 vertices (section 5.3). The GPU also *redraws* 3,200 vertices per frame, or 192,000/s at 60 fps, from buffers it already holds.

At the slowest timebase, decimation reduces 1,000,000 samples to 1,600 points per channel (625:1).

**Estimated CPU on the target** (assumed cycle counts, not measurements):

| Work | Assumption | Share of 1 GHz |
|---|---|---:|
| Generation | 2 MS/s × 30 cycles, noise on | 6% |
| Trigger search | 1 MS/s × 8 cycles | 1% |
| Decimation, worst case | 2 MS/s × 10 cycles | 2% |
| Measurements, worst case | 2 MS/s × 30 cycles | 6% |
| Thread wake-ups | About 490/s × 20 µs | 1% |
| GUI and rendering | 60 fps × 5 ms | 30% |
| Readouts, stats, logging | Allowance | 2% |
| **Total** | | **48%** |

Rendering dominates and is the least certain: at 10 ms per frame the total becomes 78%. Phase 4's single-core run gives a relative check, not proof, because a PC core is far faster than a Cortex-A8.

## 8. Changes from the reference architecture

| Change | Reason |
|---|---|
| Settings cross threads through a triple buffer | The reference shows the arrow but no mechanism; workers need consistent snapshots |
| The frame counter listens to the window, not the waveform item | `frameSwapped` counts frames actually shown |
| Measurements run at most 5 times per second | Readouts cannot update faster |
| Frames are requested continuously in Run | Makes fps a measure of display health |

## 9. Assumptions

- On the target, Qt, its libraries and the GL driver use about 120 MB, and Linux and services about 100 MB. The PC needs more for the first (section 6).
- Qt keeps up to three copies of the waveform vertices.
- The component format (input / processing / output) follows the task text, because the prep files it refers to were not supplied.

Two earlier assumptions have been checked on the development PC:

- **`QQuickWindow::update()` redraws without uploading unchanged geometry.** Qt's upload log at 100 ms/div shows 106 frames/s but only about 3 trace uploads per second. No fallback is needed.
- **An OpenGL ES 2.0 context can be requested under WSLg.** The driver answers with ES 3.1, which includes 2.0, and the panel runs normally. This does not prove that nothing beyond 2.0 is used.

## 10. Limitations

- **Target CPU use is unproven.** The estimate depends mostly on rendering cost, and a PC core is far faster than a Cortex-A8.
- **WSLg is not the target.** Its GPU differs, and EGLFS is not exercised. Frame pacing depends on the platform plugin: with `wayland`, the default here, the panel runs at 60 fps, but `xcb` does not wait for vsync and runs at 70 to 130 fps. If `GALLIUM_DRIVER=d3d12` is not set, rendering falls back to software (`llvmpipe`), so soak runs set it explicitly and count only if the logged renderer is D3D12.
- **The waveform needs OpenGL.** With Qt's software renderer the controls and readouts appear, but the plot stays empty. See [DEPLOYMENT.md](DEPLOYMENT.md#4-if-the-processor-has-no-gpu).
- **Slow timebases update slowly:** up to 1 s per record at 100 ms/div. Roll mode is out of scope.
- **Signals between records are not shown.** Only captured records reach the screen.
- **Noise can make the frequency readout too high.** On a noisy sine, extra crossings may be counted: 1.446 kHz was seen on a 1 kHz sine. The ±1% requirement applies only to clean signals.
- **A small leak needs a long run.** The app's own memory moves in steps while settings change, and a straight-line fit cannot tell a step from growth. Most are below 200 KB.
- **One step is much larger: 1.6 MB from Qt's window frame.** On a Wayland desktop, Qt draws the title bar and borders into a picture as large as the window (806 × 513 pixels × 4 bytes = 1,653,912 bytes). When it redraws the frame, it creates the new picture before it frees the old one, so one later redraw can extend the heap by a second picture. This was found by tracing the heap extension to `QWaylandAbstractDecoration::contentImage()`. None of our code is involved.
  - **It happens at most once.** With about 100 forced redraws, Qt alternated between the same two memory blocks and memory did not grow.
  - **The moment is random.** It came at 8:26 in two runs, during start-up in another, and not at all in others with the same seed. What makes Qt redraw the frame in a normal run is not known.
  - **The target is not affected.** EGLFS has no window frames.
  - **It can distort the leak check:**

    | Run | Measured growth | Without the step |
    |---|---:|---:|
    | 10 min, leak of 50 KB/min ([trial](../runs/trial-10min/)) | +245 KB/min | +53.5 KB/min |
    | 9 min, no leak | +115 KB/min | −1.5 KB/min |
    | [20 min, no leak](../runs/no-leak-20min/), step did not occur | −2.7 KB/min | |

    In a 1-hour run with 5 minutes of warm-up it would add up to 44 KB/min, depending on when it comes. That is enough for a false FAIL.
- **Short stalls of the display.** In the 20-minute run, no frame was shown for about 0.8 s at 471, 643 and 815 s. The panel's CPU use fell and no samples were lost, so it was waiting and not overloaded. The regular distance of 172 s suggests a cause outside the panel, but this is not proven. 99.4% of live seconds still had at least 30 fps.
- **The wall clock is unreliable under WSL2.** It jumped ahead by 20 s in 8 minutes. The app times everything on the monotonic clock, but log timestamps are wall-clock times, so intervals between them can look too long. The monitor also measures on the monotonic clock and gives both times in its CSV file.

## 11. Settled choices

1. **Signal frequencies are 1-2-5 presets only.** This is what makes ±1% achievable for every clean signal. Any frequency from 10 Hz to 100 kHz would need interpolated peaks and edges.
2. **The fastest-timebase glitch screenshot triggers on the spike.** At 10 µs/div the spike is rarely in view otherwise.
