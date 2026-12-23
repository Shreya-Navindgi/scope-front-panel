# Design

## Context

See `proposal.md` for motivation. The repository holds only `docs/task.pdf`, `docs/CHECKLIST.pdf` and tooling, so nothing existing constrains the design.

| | Target | Development |
|---|---|---|
| CPU | 1 × Cortex-A8, 1 GHz | 6 cores (WSL2) |
| RAM | 512 MB, shared with the OS | 7.6 GB |
| Graphics | OpenGL ES 2.0 | WSLg |
| Platform plugin | EGLFS, full screen, no window manager | xcb or wayland, fixed 800 × 480 window |
| Software | Embedded Linux, Qt 6 | Ubuntu 24.04, Qt 6.8.3, Python 3.12, psutil 7.2.2 |

Three facts shape everything below:

1. **One core.** Extra threads add no throughput. A thread is justified only if it keeps something else from being blocked.
2. **Data far exceeds pixels.** The slowest timebase has 1,000,000 samples per channel for 800 columns.
3. **Memory growth is the failure we are testing for.** Any avoidable growth, even harmless warm-up, makes the leak test less trustworthy.

## Goals / Non-Goals

**Goals:**
- The GUI thread never waits for generation, triggering, decimation or measurement.
- All app buffers are allocated and touched at start-up.
- A single-sample spike inside a displayed record is always drawn.
- Every number is either calculated here or labelled as an estimate with a plan to measure it.

**Non-Goals:**
- Roll mode, sinc interpolation, or a gapless display of every trigger.
- Proving target CPU use. That needs hardware, or at least Phase 4 measurements.
- Defining class interfaces; Phases 2 and 3 do that.

## Components

### Front panel app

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
| Soak driver (`--soak --seed`) | Seed | Seeded random setting change every 2–5 s | Changes to the settings model, each logged |
| Leak injector (`--inject-leak`) | KB per minute | Allocates 4 KB blocks on schedule, writes to them, never frees | Deliberate memory growth |
| Logger | Qt log messages, QML warnings | Adds timestamp, level and category | Log file |

### Resource monitor (Python + psutil)

| Component | Input | Processing | Output |
|---|---|---|---|
| Attach / launch | `--pid`, `--name` or `-- command` | Finds or starts the app; verifies identity by PID **and** start time | Process handle, stats source |
| Sampler | Monotonic clock, interval | Wakes at `t0 + k × interval`; never `now + interval` | Sample ticks; late and gap events |
| OS counters | `/proc`, psutil | CPU % from time deltas; RSS, USS, PSS; thread names; system CPU and memory | One sample row, one row per thread |
| Stats reader | App stats line | Parses JSON; checks the sequence number for stale data | fps, state, timebase |
| CSV writer | Rows | Appends; flushes at least every 10 s | `samples.csv`, `threads.csv` |
| Live view | Newest row, 60 s history | Redraws the console from a fixed-length queue | Current values and trend |
| Report | CSV files after the run | Statistics, straight-line fit of USS after warm-up, plots | HTML report with PASS/FAIL |

## Decisions

### D1. Two worker threads, plus Qt's GUI and render threads

`SignalGen` produces samples. `Acquisition` triggers, decimates and measures.

- **Why the generator is separate:** it stands in for acquisition hardware, which does not pause while the CPU processes a record. In a real product this thread is replaced by a DMA driver and the rest is unchanged.
- **Why the processing stages share one thread:** they run in sequence on the same record. Splitting them would add context switches and hand-offs but no speed on one core.
- *Alternatives:* one worker for everything (a long record would stall generation); one thread per stage (more switches, no gain on one core).

`Acquisition` runs at nice +5, so a long record gives way to generation and rendering. Threads are named through `QThread::setObjectName`; Linux keeps only 15 characters, and all names fit.

### D2. Lock-free single-producer/single-consumer ring buffer per channel

- **Size:** 2²¹ = 2,097,152 samples per channel. The longest record is 1,000,000 samples; 2²⁰ would leave only 48,576 samples (49 ms) of slack, while 2²¹ leaves 1,097,152 (1.1 s).
- **Ownership rule:** the producer writes only free space, and the consumer releases samples only once finished with them. Acquisition can therefore read a record in place, with no lock and no 8 MB copy.
- **Retention:** the consumer keeps the latest 1,000,000 samples, so pre-trigger data is ready after a timebase change.
- **Blocks:** 4,096 divides the capacity exactly, so a block never straddles the wrap point and can be generated directly in the ring.
- **Indexes:** free-running unsigned 32-bit counters, compared by subtraction. They wrap after 71.6 minutes, longer than any soak run, so a unit test must start them near the wrap point.
- **When full:** the block is dropped for *both* channels, keeping them time-aligned. The generator counts it and publishes the position of the break; acquisition discards history before the break, so no record spans it.
- *Alternatives:* mutex (a low-priority thread holding the lock could delay the producer); overwrite-oldest (the consumer could read data while it changes); queued signals carrying sample vectors (allocates memory 244 times per second).

A semaphore wakes acquisition once per block. It carries no data.

### D3. One "latest value" triple buffer for everything else that crosses threads

Three fixed slots: the writer owns one, the reader owns one, and an atomic exchange swaps the third. Neither side waits, and the reader always gets a complete, newest value. Older values are skipped, which is right for a display.

| Data | Writer → reader |
|---|---|
| Display frame | `Acquisition` → render thread, during sync |
| Measurements | `Acquisition` → GUI thread, 200 ms timer (so at most 5 updates/s) |
| Settings snapshot | GUI thread → `SignalGen`, and a separate copy → `Acquisition` |

Counters (frames, acquisitions, dropped blocks, timings) are single atomics.

- *Alternatives:* mutex with double buffering (simple, but if the holder is descheduled on one core, the render thread waits); queued signals (events can pile up when the GUI is slow, and workers would need event loops).

### D4. GUI thread versus render thread

| GUI thread | Render thread (`QSGRenderThread`) |
|---|---|
| Touch events, QML bindings, animations | `updatePaintNode()`: takes the newest frame, fills vertices |
| Settings model, soak driver, leak injector | Uploads geometry, issues GLES2 draw calls |
| Reading measurements, updating readouts | Swaps buffers and waits for vsync |
| Once per frame while running: requests the next frame | Emits `frameSwapped`, which increments the frame counter |
| Once per second: stats line and log summary | |

The GUI thread is blocked during **sync**, while `updatePaintNode()` runs. That is the only point where the two meet, so the work there is limited to converting at most 3,200 points. The threaded render loop still helps on one core: waiting for vsync blocks the render thread, not touch handling. The app sets `QSG_RENDER_LOOP=threaded` explicitly and logs the loop in use, because Qt may choose another loop for some drivers.

### D5. Object ownership

| Object | Owner thread | Others may |
|---|---|---|
| Signal generator, sine and noise tables | `SignalGen` | — |
| Ring storage | Shared: free space `SignalGen`, unreleased data `Acquisition` | — |
| Trigger, decimator, measurements | `Acquisition` | — |
| Triple-buffer slots | One writer, one reader each | Swap by atomic exchange only |
| Settings model, soak driver, stats publisher, leak injector, QML engine | GUI | — |
| Waveform item | GUI | Render thread reads it during sync, while the GUI is blocked |
| Scene-graph nodes and geometry | Render | — |
| Log file | Logger, behind a mutex | Workers log only rare errors; their timings go through atomics |

Shutdown order: stop `SignalGen`, wake and stop `Acquisition`, join both, then destroy the QML engine and buffers.

### D6. Trigger behaviour

- The trigger point is at the screen centre: half the record before it, half after.
- The search checks **every** sample while armed. Hysteresis is 0.1 division, so noise on an edge does not fire twice.
- After a trigger, hold-off lasts for one record or 16,667 samples (16.7 ms), whichever is longer. Records never overlap, so decimation never handles more samples than arrive (2 MS/s).
- The 100 ms Auto timeout is counted as 100,000 samples, not wall time, which makes it exact and testable without a clock.
- After a timebase or trigger change, any partial record is dropped and the search restarts.
- Stop keeps the last complete frame. The generator keeps running, as a real signal would, and acquisition discards the samples.

### D7. Decimation: min/max per column, joined as one line

- The plot is 800 × 400 px (10 × 8 divisions of 80 × 50 px). The remaining 800 × 80 px strip holds controls; readouts overlay the plot.
- **More than 1,600 samples:** column *c* covers samples ⌊c·N/800⌋ up to ⌊(c+1)·N/800⌋. Every sample falls in exactly one column, so a spike is always that column's minimum or maximum.
- **1,600 samples or fewer:** every sample is drawn as its own point.
- Each pair is emitted in the order it occurred and all columns form one line strip. Separate vertical bars would leave gaps at the edges of a square wave.
- *Alternatives:* every n-th sample or averaging (both hide glitches); LTTB (keeps visual shape but does not guarantee extremes).

**Limit:** decimation cannot show a spike that was never captured. At 10 µs/div the screen covers 100 µs, so a once-per-second spike rarely lands in a record. To show it, set the trigger level between the signal peak and the spike (for example 2× amplitude) in Normal mode. This works because the search checks every sample. The fastest-timebase screenshot will use this setup.

### D8. Rendering: custom `QQuickItem` with scene-graph geometry

- One line-strip node per channel, using a flat-colour material that runs on GLES2, with 1-pixel lines because wider ones are optional in GLES2.
- Geometry is always 1,600 vertices per channel. Short records repeat their last point. Qt 6.8 geometry reallocates when its vertex count changes, so a constant count keeps memory fixed.
- Off-screen spikes are clipped to the plot and stay visible up to its edge.
- Frames hold volts, so V/div changes still work in Stop.
- The app has a single window and in-scene popups, since EGLFS supports one full-screen window.
- *Alternative:* `QQuickPaintedItem` paints on the CPU and re-uploads an 800 × 400 × 4 = 1.28 MB texture per frame (77 MB/s at 60 fps), versus at most 1.5 MB/s of vertices here.

### D9. Frame rate means "is the display keeping up"

Qt draws only when something changes, so a slow signal would look like a slow display: a 10 Hz signal triggers only 10 times a second at any fast timebase. While running, the GUI therefore requests one frame per vsync with `QQuickWindow::update()`, which redraws without re-uploading unchanged geometry.

- **fps** = `frameSwapped` count ÷ measured time. In Run it should be near 60 at every timebase, and a dip means the display was late.
- **acquisitions/s** is published separately and shows how often the *data* changed.
- **Stopped:** no frames are requested, so fps falls to about 0. That is expected.
- **`live`** is true only if the app was running at ≤ 2 ms/div for the whole second. The ≥ 30 fps target applies to live seconds.

**Trade-off:** redrawing unchanged data costs CPU. If the target cannot sustain 60 fps, the fallback is a 30 Hz request rate, but that leaves no margin against the ≥ 30 fps target.

### D10. Signals and measurements that can meet ±1%

| Problem | Size of error | Decision |
|---|---|---|
| Vrms over a partial period | Up to 3.6% for ≥ 2 periods | Compute over whole periods, between same-direction crossings |
| Sine peaks missed at 100 kHz (10 samples per period) | Vpp up to 4.9% low | Even whole-sample periods, starting at the peak |
| Square edges fall between samples | ±1 sample, up to 2% over a 50-sample period | Same: whole-sample periods |

The generator offers frequencies in 1-2-5 steps from 10 Hz to 100 kHz. Each has an even, whole number of samples per period (100,000 down to 10), and phase comes from a sample counter that resets every period, so it never drifts. Amplitude means peak, so Vpp = 2 × amplitude.

**Limit to state openly:** ±1% holds for these frequencies. Arbitrary high frequencies would need interpolation, which is outside this design. Readings show `---` with fewer than two periods in the record.

Samples are float32: 16-bit integers would save 8 MB but need per-channel scaling to cover 10 mV to 30 V spikes, and Cortex-A8 NEON handles single-precision floats well.

### D11. Stats transport: JSON lines on stdout, or a status file

- **Monitor launches the app:** `--stats stdout`, one JSON line per second. No ports, names or clean-up.
- **Monitor attaches later:** stdout is not reachable, so `--stats file=<path>` atomically replaces a one-line file on tmpfs. It never grows.
- Each line has a sequence number, so stale data is recorded as missing.
- Before writing to stdout the app checks that the pipe has room; if not, it drops the line. A stalled monitor must never block the GUI.
- *Alternative:* a local socket covers both cases but adds connection handling for one line per second.

### D12. Monitor: single-threaded Python

- One loop waits for either the next deadline or stats input. Late samples are logged; missed ones are recorded as gaps, never made up in a burst.
- **100% CPU means one core.** Linux counts CPU time in 10 ms ticks, so 1-second samples resolve 1%, and 100 ms samples only 10%.
- The leak verdict uses USS, because RSS includes shared library pages.
- History for the live view is capped at 60 s. The report reads the CSV after sampling ends.
- *Alternative:* C++ would suit the target better, but Python is quicker to test and analyse with. On the target, a small `/proc` reader collects the same numbers (Phase 4 `DEPLOYMENT.md`).

### D13. Changes from the reference architecture

| Change | Reason |
|---|---|
| Settings also cross threads, through the triple buffer | The reference draws the arrow but no mechanism; workers need consistent snapshots |
| Frame counter listens to the window, not the waveform item | `frameSwapped` counts frames actually shown |
| Measurements run at most 5 times per second | Readouts cannot update faster, so more would waste CPU |
| Frames are requested continuously in Run | Makes fps a measure of display health (D9) |

## Memory budget

**App-owned buffers** (all allocated and written at start-up, so they do not appear as growth later):

| Buffer | Calculation | Bytes |
|---|---|---:|
| Ring buffers | 2 channels × 2,097,152 samples × 4 | 16,777,216 |
| Display frames | 3 slots × (2 × 1,600 points × 4 + 64 header) | 38,592 |
| Waveform vertices | 3 copies (CPU, staging, GPU) × 2 × 1,600 × 8 | 76,800 |
| Graticule and marker | Allowance | 4,096 |
| Sine table | 4,097 × 4 | 16,388 |
| Noise table | 65,536 × 4 | 262,144 |
| Measurements | 3 slots × 64 | 192 |
| Settings snapshots | 2 readers × 3 slots × 128 | 768 |
| Log and stats buffers | Allowance | 8,192 |
| Worker stacks | 2 × 256 KB | 524,288 |
| **Total** | | **17,708,676 (16.9 MB)** |

The three vertex copies are an assumption about Qt's internals.

**Whole system against 512 MB** (1 MB = 1,048,576 bytes):

| Item | Basis | MB |
|---|---|---:|
| App-owned buffers | Calculated above | 16.9 |
| Framebuffers | 3 × 800 × 480 × 4, plus 800 × 480 × 4 depth/stencil | 5.9 |
| Qt libraries, QML engine, fonts, GL driver | *Estimate, measured in Phase 2* | 120 |
| Linux and other services | *Estimate* | 100 |
| Native monitor collector | *Estimate* | 5 |
| **Total** | **48% of 512 MB** | **247.7** |
| **Free** | | **264.3** |

If the Qt estimate is wrong by a factor of two, the total is 367.7 MB (72%), which still fits. The buffers we control are 3.3% of RAM, so Qt is the item to measure first.

## Data rates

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

Points/s cover both channels. "Uploaded" exceeds "distinct" at fast timebases because geometry is padded to 1,600 vertices (D8). The GPU also *redraws* 3,200 vertices per frame, or 192,000/s at 60 fps, from buffers it already holds.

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

## Diagrams

### 1. Components

```mermaid
flowchart TB
    subgraph APP["Front panel app (C++ / QML)"]
        GEN["Signal generator<br/>2 × 1 MS/s"] --> RING[("Ring buffers<br/>2 × 2,097,152 samples")]
        RING --> ACQ["Acquisition<br/>edge trigger, Auto / Normal"]
        ACQ --> DEC["Decimator<br/>min/max per column"]
        ACQ --> MEAS["Measurements<br/>Vpp, Vrms, frequency"]
        DEC --> LATEST[("Latest frame<br/>3 slots")]
        LATEST --> WAVE["Waveform item<br/>custom QQuickItem"]
        WAVE --> FC["Frame counter"]
        FC --> STATS["Stats publisher<br/>1 line per second"]
        ACQ -->|"state, acq/s"| STATS
        GEN -->|"dropped blocks"| STATS
        MEAS --> UI["QML UI<br/>controls, readouts"]
        UI <--> SET["Settings model"]
        SOAK["Soak driver"] --> SET
        SET --> GEN
        SET --> ACQ
        SET --> WAVE
        LEAK["Leak injector"]
    end
    subgraph MON["Resource monitor (Python)"]
        ATT["Attach / launch"] --> SAMP["Sampler<br/>monotonic schedule"]
        OS[("OS counters<br/>/proc, psutil")] --> SAMP
        SAMP --> CSV[("samples.csv<br/>threads.csv")]
        SAMP --> LIVE["Live view"]
        CSV --> REP["Report<br/>PASS / FAIL"]
    end
    STATS -.->|"fps, state, timebase"| SAMP
```

### 2. One displayed frame

```mermaid
sequenceDiagram
    participant G as SignalGen thread
    participant R as Ring buffers
    participant A as Acquisition thread
    participant L as Latest frame (3 slots)
    participant U as GUI thread
    participant Q as Render thread
    participant P as GPU and display
    loop Every 4.096 ms
        G->>R: Write 4,096 samples per channel
        G->>A: Wake (semaphore)
    end
    A->>R: Search new samples for the trigger
    Note over A: Trigger found, wait for the second half of the record
    A->>R: Read the record in place
    A->>A: Decimate to 1,600 points or fewer per channel
    A->>L: Publish frame (atomic swap)
    A->>R: Release old samples
    U->>L: New frame available?
    L-->>U: Yes
    U->>U: Mark waveform item for update
    U->>Q: Sync
    activate Q
    Note over U,Q: GUI thread blocked during sync only
    Q->>L: Take newest frame (atomic swap)
    Q->>Q: Convert volts to pixels, fill vertices
    Q-->>U: Sync done, GUI continues
    Q->>P: Upload vertices, draw, swap buffers
    P-->>Q: vsync
    deactivate Q
    Q->>Q: frameSwapped, increment frame counter
```

### 3. Threads and ownership

```mermaid
flowchart LR
    subgraph T1["SignalGen thread"]
        GEN["Signal generator<br/>sine and noise tables"]
    end
    subgraph T2["Acquisition thread (nice +5)"]
        ACQ["Trigger, decimator,<br/>measurements"]
    end
    subgraph T3["GUI thread (scope-panel)"]
        SET["Settings model"]
        QML["QML engine and controls"]
        ITEM["Waveform item"]
        MISC["Stats publisher, soak driver,<br/>leak injector"]
    end
    subgraph T4["Render thread (QSGRenderThread)"]
        NODES["Scene-graph nodes<br/>and vertices"]
    end
    GEN ==>|"lock-free ring buffers"| ACQ
    ACQ ==>|"triple buffer: frame"| NODES
    ACQ -->|"triple buffer: measurements"| QML
    SET -->|"triple buffer: settings"| GEN
    SET -->|"triple buffer: settings"| ACQ
    ITEM -->|"sync, GUI blocked"| NODES
    NODES -.->|"atomic frame count"| MISC
    ACQ -.->|"atomic counters"| MISC
    GEN -.->|"atomic drop count"| MISC
```

### 4. Acquisition states

```mermaid
stateDiagram-v2
    [*] --> Armed: App starts in Run
    Armed --> Triggered: Edge found
    Armed --> Auto: Auto mode, no edge in 100,000 samples (100 ms)
    Triggered --> Armed: Record complete, frame published, hold-off over
    Auto --> Auto: Free-run record published
    Auto --> Triggered: Edge found
    Auto --> Armed: Mode set to Normal, or settings changed
    Triggered --> Armed: Settings changed, partial record dropped
    Armed --> Stopped: Stop
    Triggered --> Stopped: Stop, partial record dropped
    Auto --> Stopped: Stop
    Stopped --> Armed: Run
    note right of Stopped
        Last complete frame stays on screen
    end note
```

### 5. One monitor sample

```mermaid
sequenceDiagram
    participant S as Sampler
    participant C as Monotonic clock
    participant A as App stats (stdout or file)
    participant K as /proc and psutil
    participant W as CSV writer
    participant V as Live view
    S->>C: Wait until t0 + k × interval
    A-->>S: Stats lines arriving meanwhile are read here
    C-->>S: Deadline reached
    S->>C: Read actual time
    alt Late by a full interval or more
        S->>S: Log a gap, skip the missed samples
    else Slightly late
        S->>S: Record the lateness
    end
    S->>K: Process and per-thread CPU times, names
    S->>K: RSS, USS, PSS, threads, open files
    S->>K: System CPU and available memory
    K-->>S: Values, or "process gone"
    alt App has exited
        S->>W: Flush, record exit code or reason
        S->>S: Finish run and build report
    else App is running
        S->>S: CPU % = CPU time delta / elapsed time
        S->>W: Append one sample row and the thread rows
        W->>W: Flush if 10 s have passed
        S->>V: Update values and 60 s trend
    end
```

## Risks / Trade-offs

- **[Target CPU figures are estimates]** → Phase 2 logs time per stage each second; Phase 4 adds a single-core run. No document calls the app "proven" on the target.
- **[WSLg may pace frames irregularly, and its GPU is not the target's]** → Hardware rendering is confirmed: with `GALLIUM_DRIVER=d3d12` set in `~/.bashrc`, `glxinfo` reports `OpenGL renderer string: D3D12 (Intel(R) Graphics)`. The app still logs the GPU renderer string and render loop at start-up, so every run records what it used. EGLFS itself is not exercised under WSLg.
- **[Rendering silently falls back to software when `GALLIUM_DRIVER` is not set]** → Without the variable, `glxinfo` reports `llvmpipe` on the same machine, and `~/.bashrc` normally applies only to interactive shells, so an app started from an IDE or script may miss it. Soak runs set `GALLIUM_DRIVER=d3d12` explicitly in the recorded command (`command.txt`), and a run counts only if the logged renderer is D3D12.
- **[Desktop OpenGL can hide GLES2 problems]** → Request an OpenGL ES 2.0 context in development and log what was granted. Phase 2 must check that WSLg supports this.
- **[`QQuickWindow::update()` might skip or re-upload]** → D9 relies on Qt 6.8 forcing a render without touching geometry. Test it first in Phase 2; the fallback is to mark the waveform item dirty every frame, costing at most 1.5 MB/s.
- **[Memory settles during warm-up and looks like a leak]** → Buffers are written at start-up, the first 5 minutes are excluded, and the threshold is justified from run 1.
- **[A small injected leak can hide in already-resident free heap]** → Phase 3 checks measured growth against the injected rate in a short run before the 1-hour soak.
- **[The repository is on `/mnt/c`, which is slow under WSL2]** → Build and write soak output on the Linux filesystem, then copy results in, so slow flushes do not distort timing.
- **[Slow timebases feel sluggish: up to 1 s per update at 100 ms/div]** → Accepted. Roll mode would fix it but is out of scope.

## Migration Plan

Not applicable: this change adds documents only. Reverting it means deleting them.

## Open questions for Session 1

The design proceeds with the stated default for each; the reviewers may change it.

- **(a) Preset frequencies or any frequency?** Default: 1-2-5 presets only (D10), which makes ±1% achievable for every clean signal. Allowing any frequency from 10 Hz to 100 kHz would need interpolated peaks and edges to stay within ±1% at the high end.
- **(b) Is triggering on the spike acceptable for the fastest-timebase glitch screenshot?** Default: yes (D7). At 10 µs/div the screen covers 100 µs, so a once-per-second spike is rarely captured unless the trigger level is set above the signal peak.
