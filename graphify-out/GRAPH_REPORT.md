# Graph Report - scope-front-panel  (2026-12-24)

## Corpus Check
- 82 files · ~36,038 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 13 file(s) not represented in the graph (top: .qml 9, (none) 3, .supp 1)

## Summary
- 1269 nodes · 2028 edges · 62 communities (52 shown, 10 thin omitted)
- Extraction: 85% EXTRACTED · 15% INFERRED · 0% AMBIGUOUS · INFERRED: 312 edges (avg confidence: 0.87)
- Token cost: 117,817 input · 0 output

## Graph Freshness
- Built from commit: `aca85d77`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor
- SignalPath
- Architecture
- AcquisitionSettings
- ChannelSettings
- SignalGenerator
- LatestValue
- PlotNode
- ADDED Requirements
- CLAUDE.md
- MeasurementsTest
- RingBuffer
- Acquisition
- DecimatorTest
- Bench
- Requirements
- FrontPanelTest
- AcquisitionTest
- ChannelBuffers
- Readouts
- SettingsModel
- Acquisition.h
- Acquisition.cpp
- FrontPanel
- ADDED Requirements
- SettingsTest
- ADDED Requirements
- Requirements
- LatestValue
- ADDED Requirements
- Requirements
- GeneratorTest
- Decisions
- ADDED Requirements
- ADDED Requirements
- Requirements
- SettingsModel.cpp
- main.cpp
- ADDED Requirements
- FrontPanel.cpp
- FrameCounter
- SignalGenerator.cpp
- Decisions
- .updatePaintNode
- Decisions
- ADDED Requirements
- Requirement: Extremes kept in every column
- RingBufferTest
- Record
- Design
- ADDED Requirements
- Constants.h
- Tasks
- Proposal
- Proposal
- Proposal
- .update
- Diagrams
- Tasks
- Tasks
- LatestValueTest

## God Nodes (most connected - your core abstractions)
1. `Acquisition` - 58 edges
2. `SettingsModel` - 57 edges
3. `SignalPath` - 48 edges
4. `ChannelSettings` - 45 edges
5. `FrontPanel` - 41 edges
6. `SignalGenerator` - 29 edges
7. `ChannelBuffers` - 29 edges
8. `Readouts` - 24 edges
9. `LatestValue` - 23 edges
10. `FrontPanelTest` - 22 edges

## Surprising Connections (you probably didn't know these)
- `D1. Two worker threads, plus Qt's GUI and render threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `D3. One "latest value" triple buffer for everything else that crosses threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `D5. Object ownership` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `5. Trigger and acquisition` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase2a-signal-core/design.md → app/src/acquisition/Acquisition.h
- `8. Hand-offs and threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase2a-signal-core/design.md → app/src/acquisition/Acquisition.h

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Resource Monitor Sampling Pipeline** — docs_task_attach_launch, docs_task_os_counters, docs_task_sampler, docs_task_samples_csv, docs_task_threads_csv, docs_task_live_view, docs_task_report [EXTRACTED 1.00]
- **Samples-to-Pixels Waveform Pipeline** — docs_task_signal_generator, docs_task_ring_buffer, docs_task_acquisition, docs_task_decimator, docs_task_waveform_item [EXTRACTED 1.00]
- **Leak Detection Validation** — docs_task_leak_injector, docs_task_run_1_normal, docs_task_run_2_leak, docs_task_memory_growth_rate, docs_task_trust_your_tools [INFERRED 0.95]

## Communities (62 total, 10 thin omitted)

### Community 1 - "Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor"
Cohesion: 0.06
Nodes (69): Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist, Checklist: Task 1 — Architecture & Design, Checklist: Task 3 — CPU & Memory Monitor, Checklist: Task 5 — Documentation, Diagrams & Logs, Checklist: Before the Final Review, Checklist: Task 2 — Front Panel App, Checklist: Fastest/Slowest Timebase Screenshots with --glitch, Checklist: Logging (+61 more)

### Community 2 - "SignalPath"
Cohesion: 0.05
Nodes (21): SignalPath::SignalPath(), SignalPath::start(), SignalPath::stop(), SignalPath, SignalPath::AcquisitionThread, SignalPath::GeneratorThread, m_generator, m_acquisition (+13 more)

### Community 3 - "Architecture"
Cohesion: 0.06
Nodes (34): 10. Limitations, 11. Settled choices, 1. Platforms, 2.1 Front panel app (C++17 / QML), 2.2 Resource monitor (Python + psutil), 2. Components, 4.1 Signal generator, 4.2 Trigger (+26 more)

### Community 4 - "AcquisitionSettings"
Cohesion: 0.07
Nodes (28): AcquisitionSettings, edge, mode, running, timebaseIndex, triggerLevel, triggerSource, voltsPerDiv (+20 more)

### Community 5 - "ChannelSettings"
Cohesion: 0.06
Nodes (21): ChannelSettings, m_amplitudeIndex, m_enabled, m_frequencyIndex, m_signalType, m_voltsPerDivIndex, ChannelSettings::amplitudeText(), ChannelSettings::frequencyText() (+13 more)

### Community 6 - "SignalGenerator"
Cohesion: 0.12
Nodes (13): SignalGenerator, kGlitchFactor, kGlitchOffset, kGlitchPeriod, kNoiseFraction, kNoiseSize, kTableSize, m_cosine (+5 more)

### Community 7 - "LatestValue"
Cohesion: 0.05
Nodes (22): DisplayFrame, columnPairs, pointCount, points, recordLength, sequence, timebaseIndex, triggered (+14 more)

### Community 8 - "PlotNode"
Cohesion: 0.05
Nodes (21): PlotNode, axes, drawnRevision, grid, kGridLines, markerArrow, markerEdge, markerLine (+13 more)

### Community 9 - "ADDED Requirements"
Cohesion: 0.07
Nodes (26): ADDED Requirements, Purpose, Requirement: Auto mode, Requirement: Edge trigger at the set level, Requirement: Hold-off, Requirement: Normal mode, Requirement: Record length follows the timebase, Requirement: Records contain no breaks (+18 more)

### Community 11 - "MeasurementsTest"
Cohesion: 0.07
Nodes (23): ChannelMeasurement, frequency, valid, vpp, vrms, Accumulator, kGroup, m_count (+15 more)

### Community 12 - "RingBuffer"
Cohesion: 0.18
Nodes (5): RingBuffer, kMask, m_data, m_head, m_tail

### Community 13 - "Acquisition"
Cohesion: 0.08
Nodes (26): Acquisition, m_acquisitions, m_collecting, m_earliestFreeRun, m_earliestTrigger, m_historyStart, m_length, m_position (+18 more)

### Community 14 - "DecimatorTest"
Cohesion: 0.10
Nodes (9): RecordView, first, firstSize, second, secondSize, decimate(), usesColumnPairs(), DecimatorTest (+1 more)

### Community 15 - "Bench"
Cohesion: 0.11
Nodes (8): Acquisition::Acquisition(), RecordSink, Bench, acquisition, buffers, records, time, State

### Community 16 - "Requirements"
Cohesion: 0.07
Nodes (26): Purpose, Requirement: Auto mode, Requirement: Edge trigger at the set level, Requirement: Hold-off, Requirement: Normal mode, Requirement: Record length follows the timebase, Requirement: Records contain no breaks, Requirement: Run and Stop (+18 more)

### Community 17 - "FrontPanelTest"
Cohesion: 0.11
Nodes (4): FrontPanelTest, m_engine, m_window, std

### Community 18 - "AcquisitionTest"
Cohesion: 0.08
Nodes (13): AcquisitionTest, Captured, beforeCentre, centre, consecutive, firstSample, length, start (+5 more)

### Community 19 - "ChannelBuffers"
Cohesion: 0.12
Nodes (9): Acquisition::releaseOldSamples(), ChannelBuffers, m_breakCount, m_breakIndex, m_breakPending, m_breaksSeen, m_droppedBlocks, m_rings (+1 more)

### Community 20 - "Readouts"
Cohesion: 0.10
Nodes (9): ChannelReadout, frequency, vpp, vrms, Readouts, m_channels, m_frameRate, m_framesAtStart (+1 more)

### Community 21 - "SettingsModel"
Cohesion: 0.09
Nodes (9): SettingsModel, m_channels, m_revision, m_running, m_timebaseIndex, m_triggerFalling, m_triggerLevel, m_triggerNormal (+1 more)

### Community 22 - "Acquisition.h"
Cohesion: 0.11
Nodes (11): AcquisitionState, Armed, Auto, Stopped, Triggered, EdgeTrigger, m_level, m_primed (+3 more)

### Community 24 - "FrontPanel"
Cohesion: 0.10
Nodes (12): FrontPanel::checkForFrame(), FrontPanel::start(), FrontPanel, m_frameCounter, m_frameRateTimer, m_glitch, m_readouts, m_resultTimer (+4 more)

### Community 25 - "ADDED Requirements"
Cohesion: 0.10
Nodes (19): ADDED Requirements, Purpose, Requirement: Constant drawing size, Requirement: Continuous redraw while running, Requirement: Graticule, Requirement: Scale matches the settings, Requirement: Trigger marker, Requirement: Waveform traces (+11 more)

### Community 27 - "ADDED Requirements"
Cohesion: 0.11
Nodes (17): ADDED Requirements, Purpose, Requirement: Glitch injection, Requirement: Identifiable generator thread, Requirement: Independent signal settings per channel, Requirement: Preset frequencies without drift, Requirement: Two channels paced to real time, Scenario: Amplitude out of range (+9 more)

### Community 28 - "Requirements"
Cohesion: 0.11
Nodes (17): Purpose, Requirement: Glitch injection, Requirement: Identifiable generator thread, Requirement: Independent signal settings per channel, Requirement: Preset frequencies without drift, Requirement: Two channels paced to real time, Requirements, Scenario: Amplitude out of range (+9 more)

### Community 29 - "LatestValue"
Cohesion: 0.14
Nodes (7): LatestValue, kFresh, kIndex, m_back, m_front, m_middle, m_slots

### Community 30 - "ADDED Requirements"
Cohesion: 0.12
Nodes (15): ADDED Requirements, Purpose, Requirement: Dropped blocks keep channels aligned, Requirement: Empty and full are distinguished, Requirement: Fixed memory, Requirement: Samples arrive intact and in order, Scenario: Buffer wraparound, Scenario: Concurrent access (+7 more)

### Community 31 - "Requirements"
Cohesion: 0.12
Nodes (15): Purpose, Requirement: Dropped blocks keep channels aligned, Requirement: Empty and full are distinguished, Requirement: Fixed memory, Requirement: Samples arrive intact and in order, Requirements, sample-buffering Specification, Scenario: Buffer wraparound (+7 more)

### Community 33 - "Decisions"
Cohesion: 0.13
Nodes (14): 1. Layout and build, 2. Ring buffer: one per channel, joined by a pair, 3. 64-bit positions inside acquisition, 4. Generator, 5. Trigger and acquisition, 6. Decimator output, 7. Measurements, 8. Hand-offs and threads (+6 more)

### Community 34 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Accurate on clean signals, Requirement: Full-resolution input, Requirement: Limited update rate, Requirement: No reading without two periods, Scenario: Constant signal, Scenario: Exactly two periods (+6 more)

### Community 35 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Change reporting, Requirement: Channel and run settings, Requirement: Stepped settings, Requirement: Trigger settings, Scenario: Invalid value, Scenario: Level limit (+6 more)

### Community 36 - "Requirements"
Cohesion: 0.13
Nodes (14): Purpose, Requirement: Accurate on clean signals, Requirement: Full-resolution input, Requirement: Limited update rate, Requirement: No reading without two periods, Requirements, Scenario: Constant signal, Scenario: Exactly two periods (+6 more)

### Community 37 - "SettingsModel.cpp"
Cohesion: 0.20
Nodes (4): SettingsModel::noteChange(), SettingsModel::timebaseText(), SettingsModel::triggerLevelText(), SettingsModel::SettingsModel()

### Community 38 - "main.cpp"
Cohesion: 0.18
Nodes (3): logPlatform(), logRendering(), main()

### Community 39 - "ADDED Requirements"
Cohesion: 0.14
Nodes (13): ADDED Requirements, Purpose, Requirement: Fixed window, Requirement: Frame-rate readout, Requirement: Measurement readouts, Requirement: Touch controls, Scenario: Closing a popup, Scenario: Less-used setting (+5 more)

### Community 40 - "FrontPanel.cpp"
Cohesion: 0.23
Nodes (5): FrontPanel::onFrameShown(), FrontPanel::onRunningChanged(), FrontPanel::pollResults(), FrontPanel::requestFrame(), QQuickWindow

### Community 41 - "FrameCounter"
Cohesion: 0.24
Nodes (3): FrameCounter, m_frames, FrontPanel

### Community 43 - "Decisions"
Cohesion: 0.17
Nodes (10): 1. Structure, 2. Settings model, 4. Geometry, 5. Readouts, 6. Start-up, 7. Tests, Decisions, Design (+2 more)

### Community 45 - "Decisions"
Cohesion: 0.17
Nodes (12): D10. Signals and measurements that can meet ±1%, D11. Stats transport: JSON lines on stdout, or a status file, D12. Monitor: single-threaded Python, D13. Changes from the reference architecture, D1. Two worker threads, plus Qt's GUI and render threads, D2. Lock-free single-producer/single-consumer ring buffer per channel, D3. One "latest value" triple buffer for everything else that crosses threads, D5. Object ownership (+4 more)

### Community 46 - "ADDED Requirements"
Cohesion: 0.17
Nodes (11): ADDED Requirements, Purpose, Requirement: Bounded output in volts, Requirement: Extremes kept in every column, Requirement: Short records are drawn sample by sample, Scenario: Column boundaries, Scenario: Fewer samples than columns, Scenario: Longest record (+3 more)

### Community 47 - "Requirement: Extremes kept in every column"
Cohesion: 0.17
Nodes (11): Purpose, Requirement: Bounded output in volts, Requirement: Extremes kept in every column, Requirement: Short records are drawn sample by sample, Requirements, Scenario: Column boundaries, Scenario: Fewer samples than columns, Scenario: Longest record (+3 more)

### Community 49 - "Record"
Cohesion: 0.18
Nodes (6): Record, channels, length, start, timebaseIndex, triggered

### Community 50 - "Design"
Cohesion: 0.18
Nodes (10): Components, Context, Data rates, Design, Front panel app, Goals / Non-Goals, Memory budget, Migration Plan (+2 more)

### Community 51 - "ADDED Requirements"
Cohesion: 0.18
Nodes (10): ADDED Requirements, Purpose, Requirement: Glitch flag, Requirement: Separate render thread, Requirement: Start-up report, Scenario: Default start, Scenario: Flag given, Scenario: Software rendering (+2 more)

### Community 53 - "Tasks"
Cohesion: 0.20
Nodes (9): 1. Project setup, 2. Buffers and hand-offs, 3. Signal generator, 4. Processing, 5. Acquisition, 6. Threads, 7. Integration checks, Tasks (+1 more)

### Community 54 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 55 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 56 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 57 - ".update"
Cohesion: 0.33
Nodes (5): 9. Assumptions, D9. Frame rate means "is the display keeping up", Risks / Trade-offs, 3. Frame flow, 1. Settings

### Community 58 - "Diagrams"
Cohesion: 0.33
Nodes (6): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Diagrams

### Community 59 - "Tasks"
Cohesion: 0.33
Nodes (5): 1. Architecture document, 2. Diagrams document, 3. Review readiness, Tasks, Workflow follow-up

### Community 60 - "Tasks"
Cohesion: 0.33
Nodes (5): 2. Display, 3. Screen and application, 4. Integration checks, Tasks, Workflow follow-up

## Knowledge Gaps
- **186 isolated node(s):** `kIndex`, `kFresh`, `m_slots`, `m_back`, `m_middle` (+181 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 617 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **10 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Acquisition` connect `Acquisition` to `SignalPath`, `AcquisitionSettings`, `Bench`, `ChannelBuffers`, `Acquisition.h`, `Acquisition.cpp`, `Decisions`, `Decisions`, `Record`, `Tasks`, `Proposal`?**
  _High betweenness centrality (0.205) - this node is a cross-community bridge._
- **Are the 16 inferred relationships involving `Acquisition` (e.g. with `.run()` and `3.1 Threads`) actually correct?**
  _`Acquisition` has 16 INFERRED edges - model-reasoned connections that need verification._
- **What connects `kIndex`, `kFresh`, `m_slots` to the rest of the system?**
  _186 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` be split into smaller, more focused modules?**
  _Cohesion score 0.06219918548685672 - nodes in this community are weakly interconnected._
- **Why does `SignalPath` connect `SignalPath` to `AcquisitionSettings`, `LatestValue`, `Acquisition`, `FrontPanelTest`, `ChannelBuffers`, `FrontPanel`, `LatestValue`?**
  _High betweenness centrality (0.164) - this node is a cross-community bridge._
- **Are the 6 inferred relationships involving `SettingsModel` (e.g. with `FrontPanel::sendSettings()` and `.stripChangesSettings()`) actually correct?**
  _`SettingsModel` has 6 INFERRED edges - model-reasoned connections that need verification._
- **Should `SignalPath` be split into smaller, more focused modules?**
  _Cohesion score 0.0514216575922565 - nodes in this community are weakly interconnected._