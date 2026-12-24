# Diagrams

The five Phase 1 design diagrams. [ARCHITECTURE.md](ARCHITECTURE.md) explains the decisions behind them.

## 1. Components

What each program contains and how data flows from generated samples to the screen, the statistics and the monitor report. Details: [Components](ARCHITECTURE.md#2-components).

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

## 2. One displayed frame

How samples become pixels, and the one short moment when the GUI thread is blocked. Details: [How data crosses threads](ARCHITECTURE.md#33-how-data-crosses-threads).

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

## 3. Threads and ownership

Which thread owns each object. Thick arrows carry signal data, thin arrows carry control and results, and dotted arrows are atomic counters. Details: [Threading model](ARCHITECTURE.md#3-threading-model).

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

## 4. Acquisition states

How the trigger moves between Stopped, Armed, Triggered and Auto. Details: [Trigger](ARCHITECTURE.md#42-trigger).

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

## 5. One monitor sample

What the monitor does at each sampling deadline, including late samples and the app exiting. Details: [Monitor](ARCHITECTURE.md#56-monitor).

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
    S->>K: RSS, USS, PSS, private dirty, threads, open files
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
