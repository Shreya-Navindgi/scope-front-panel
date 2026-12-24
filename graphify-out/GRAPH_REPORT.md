# Graph Report - scope-front-panel  (2026-12-24)

## Corpus Check
- 48 files · ~24,933 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 4 file(s) not represented in the graph (top: (none) 3, .supp 1)

## Summary
- 775 nodes · 1252 edges · 30 communities (25 shown, 5 thin omitted)
- Extraction: 86% EXTRACTED · 14% INFERRED · 0% AMBIGUOUS · INFERRED: 181 edges (avg confidence: 0.87)
- Token cost: 117,817 input · 0 output

## Graph Freshness
- Built from commit: `f7f15c39`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Record
- Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor
- SignalPath
- Architecture
- AcquisitionSettings
- Design
- SignalGenerator
- LatestValue
- Proposal
- Tasks
- CLAUDE.md
- MeasurementsTest
- RingBuffer
- Acquisition
- DecimatorTest
- Bench
- ADDED Requirements
- Decisions
- AcquisitionTest
- .twoThreadsWithDrops
- ADDED Requirements
- ADDED Requirements
- ADDED Requirements
- Acquisition.cpp
- ChannelBuffers
- Crossings
- ADDED Requirements
- RecordSink
- Proposal
- .release

## God Nodes (most connected - your core abstractions)
1. `Acquisition` - 53 edges
2. `SignalPath` - 46 edges
3. `ChannelBuffers` - 29 edges
4. `SignalGenerator` - 29 edges
5. `LatestValue` - 21 edges
6. `AcquisitionTest` - 21 edges
7. `RingBuffer` - 20 edges
8. `AcquisitionSettings` - 20 edges
9. `Bench` - 19 edges
10. `settings()` - 18 edges

## Surprising Connections (you probably didn't know these)
- `5. Trigger and acquisition` --references--> `Acquisition`  [INFERRED]
  openspec/changes/phase2a-signal-core/design.md → app/src/acquisition/Acquisition.h
- `8. Hand-offs and threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/phase2a-signal-core/design.md → app/src/acquisition/Acquisition.h
- `What Changes` --references--> `Acquisition`  [INFERRED]
  openspec/changes/phase2a-signal-core/proposal.md → app/src/acquisition/Acquisition.h
- `6. Threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/phase2a-signal-core/tasks.md → app/src/acquisition/Acquisition.h
- `3.1 Threads` --references--> `Acquisition`  [INFERRED]
  docs/ARCHITECTURE.md → app/src/acquisition/Acquisition.h

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Resource Monitor Sampling Pipeline** — docs_task_attach_launch, docs_task_os_counters, docs_task_sampler, docs_task_samples_csv, docs_task_threads_csv, docs_task_live_view, docs_task_report [EXTRACTED 1.00]
- **Samples-to-Pixels Waveform Pipeline** — docs_task_signal_generator, docs_task_ring_buffer, docs_task_acquisition, docs_task_decimator, docs_task_waveform_item [EXTRACTED 1.00]
- **Leak Detection Validation** — docs_task_leak_injector, docs_task_run_1_normal, docs_task_run_2_leak, docs_task_memory_growth_rate, docs_task_trust_your_tools [INFERRED 0.95]

## Communities (30 total, 5 thin omitted)

### Community 0 - "Record"
Cohesion: 0.05
Nodes (8): Record, channels, length, start, timebaseIndex, triggered, usesColumnPairs(), LatestValueTest

### Community 1 - "Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor"
Cohesion: 0.06
Nodes (69): Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist, Checklist: Task 1 — Architecture & Design, Checklist: Task 3 — CPU & Memory Monitor, Checklist: Task 5 — Documentation, Diagrams & Logs, Checklist: Before the Final Review, Checklist: Task 2 — Front Panel App, Checklist: Fastest/Slowest Timebase Screenshots with --glitch, Checklist: Logging (+61 more)

### Community 2 - "SignalPath"
Cohesion: 0.05
Nodes (24): AcquisitionState, Armed, Auto, Stopped, Triggered, SignalPath::SignalPath(), SignalPath::start(), SignalPath::stop() (+16 more)

### Community 3 - "Architecture"
Cohesion: 0.06
Nodes (33): 10. Limitations, 11. Settled choices, 1. Platforms, 2.1 Front panel app (C++17 / QML), 2.2 Resource monitor (Python + psutil), 2. Components, 4.1 Signal generator, 4.2 Trigger (+25 more)

### Community 4 - "AcquisitionSettings"
Cohesion: 0.05
Nodes (31): EdgeTrigger, m_level, m_primed, m_rearmLevel, m_sign, AcquisitionSettings, edge, mode (+23 more)

### Community 5 - "Design"
Cohesion: 0.06
Nodes (31): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Components, Context, D10. Signals and measurements that can meet ±1% (+23 more)

### Community 6 - "SignalGenerator"
Cohesion: 0.07
Nodes (19): SignalGenerator::skipBlock(), SignalGenerator, kGlitchFactor, kGlitchOffset, kGlitchPeriod, kNoiseFraction, kNoiseSize, kTableSize (+11 more)

### Community 7 - "LatestValue"
Cohesion: 0.05
Nodes (24): LatestValue, kFresh, kIndex, m_back, m_front, m_middle, m_slots, DisplayFrame (+16 more)

### Community 8 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 9 - "Tasks"
Cohesion: 0.33
Nodes (5): 1. Architecture document, 2. Diagrams document, 3. Review readiness, Tasks, Workflow follow-up

### Community 11 - "MeasurementsTest"
Cohesion: 0.10
Nodes (14): ChannelMeasurement, frequency, valid, vpp, vrms, Accumulator, kGroup, m_count (+6 more)

### Community 12 - "RingBuffer"
Cohesion: 0.11
Nodes (6): RingBuffer, kMask, m_data, m_head, m_tail, RingBufferTest

### Community 13 - "Acquisition"
Cohesion: 0.09
Nodes (23): Acquisition, m_acquisitions, m_collecting, m_earliestFreeRun, m_earliestTrigger, m_historyStart, m_length, m_position (+15 more)

### Community 14 - "DecimatorTest"
Cohesion: 0.11
Nodes (8): RecordView, first, firstSize, second, secondSize, decimate(), DecimatorTest, RecordView

### Community 15 - "Bench"
Cohesion: 0.09
Nodes (17): Bench, acquisition, buffers, records, signal, time, Captured, beforeCentre (+9 more)

### Community 16 - "ADDED Requirements"
Cohesion: 0.07
Nodes (26): ADDED Requirements, Purpose, Requirement: Auto mode, Requirement: Edge trigger at the set level, Requirement: Hold-off, Requirement: Normal mode, Requirement: Record length follows the timebase, Requirement: Records contain no breaks (+18 more)

### Community 17 - "Decisions"
Cohesion: 0.08
Nodes (23): 1. Layout and build, 2. Ring buffer: one per channel, joined by a pair, 3. 64-bit positions inside acquisition, 4. Generator, 5. Trigger and acquisition, 6. Decimator output, 7. Measurements, 8. Hand-offs and threads (+15 more)

### Community 18 - "AcquisitionTest"
Cohesion: 0.15
Nodes (3): AcquisitionTest, settings(), square()

### Community 20 - "ADDED Requirements"
Cohesion: 0.11
Nodes (17): ADDED Requirements, Purpose, Requirement: Glitch injection, Requirement: Identifiable generator thread, Requirement: Independent signal settings per channel, Requirement: Preset frequencies without drift, Requirement: Two channels paced to real time, Scenario: Amplitude out of range (+9 more)

### Community 21 - "ADDED Requirements"
Cohesion: 0.12
Nodes (15): ADDED Requirements, Purpose, Requirement: Dropped blocks keep channels aligned, Requirement: Empty and full are distinguished, Requirement: Fixed memory, Requirement: Samples arrive intact and in order, Scenario: Buffer wraparound, Scenario: Concurrent access (+7 more)

### Community 22 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Accurate on clean signals, Requirement: Full-resolution input, Requirement: Limited update rate, Requirement: No reading without two periods, Scenario: Constant signal, Scenario: Exactly two periods (+6 more)

### Community 24 - "ChannelBuffers"
Cohesion: 0.15
Nodes (7): ChannelBuffers, m_breakCount, m_breakIndex, m_breakPending, m_breaksSeen, m_droppedBlocks, m_rings

### Community 25 - "Crossings"
Cohesion: 0.18
Nodes (9): Crossings, count, firstIndex, firstSquares, firstTime, lastIndex, lastSquares, lastTime (+1 more)

### Community 26 - "ADDED Requirements"
Cohesion: 0.17
Nodes (11): ADDED Requirements, Purpose, Requirement: Bounded output in volts, Requirement: Extremes kept in every column, Requirement: Short records are drawn sample by sample, Scenario: Column boundaries, Scenario: Fewer samples than columns, Scenario: Longest record (+3 more)

### Community 28 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

## Knowledge Gaps
- **132 isolated node(s):** `Stopped`, `Armed`, `Triggered`, `Auto`, `channels` (+127 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 376 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **5 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Acquisition` connect `Acquisition` to `Record`, `SignalPath`, `AcquisitionSettings`, `Bench`, `Decisions`, `.twoThreadsWithDrops`, `Acquisition.cpp`, `ChannelBuffers`, `RecordSink`, `Proposal`, `.release`?**
  _High betweenness centrality (0.248) - this node is a cross-community bridge._
- **Are the 11 inferred relationships involving `Acquisition` (e.g. with `.run()` and `3.1 Threads`) actually correct?**
  _`Acquisition` has 11 INFERRED edges - model-reasoned connections that need verification._
- **What connects `Stopped`, `Armed`, `Triggered` to the rest of the system?**
  _132 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Record` be split into smaller, more focused modules?**
  _Cohesion score 0.05263157894736842 - nodes in this community are weakly interconnected._
- **Why does `SignalPath` connect `SignalPath` to `Record`, `AcquisitionSettings`, `LatestValue`, `Acquisition`, `ChannelBuffers`?**
  _High betweenness centrality (0.151) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `SignalPath` (e.g. with `.neverStarted()` and `.runsInRealTime()`) actually correct?**
  _`SignalPath` has 3 INFERRED edges - model-reasoned connections that need verification._
- **Should `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` be split into smaller, more focused modules?**
  _Cohesion score 0.06219918548685672 - nodes in this community are weakly interconnected._