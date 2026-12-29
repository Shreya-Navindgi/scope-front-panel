# Graph Report - scope-front-panel  (2026-12-29)

## Corpus Check
- 169 files · ~76,233 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 39 file(s) not represented in the graph (top: .log 15, .csv 10, .qml 9)

## Summary
- 2381 nodes · 3959 edges · 137 communities (117 shown, 20 thin omitted)
- Extraction: 87% EXTRACTED · 13% INFERRED · 0% AMBIGUOUS · INFERRED: 532 edges (avg confidence: 0.87)
- Token cost: 117,817 input · 0 output

## Graph Freshness
- Built from commit: `6b688846`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Readouts
- Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor
- SignalPath
- Architecture
- convo_log.py
- ChannelSettings
- SignalGenerator
- DisplayFrame
- ShapeNode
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
- cli.py
- SettingsModel
- AcquisitionSettings
- Acquisition.cpp
- FrontPanel
- Options
- SettingsTest
- ADDED Requirements
- Requirements
- LatestValue
- ADDED Requirements
- Requirements
- LeakInjector
- Decisions
- ADDED Requirements
- Requirements
- .apply
- main.cpp
- StageTimer
- qttest
- analysis.py
- RecordProcessor
- Design
- Run
- Decisions
- ADDED Requirements
- Requirement: Extremes kept in every column
- Logger.cpp
- Record
- ADDED Requirements
- ADDED Requirements
- FrameCounter
- Panel: `app.log`
- Proposal
- Proposal
- Requirements
- Performance
- .sample_all
- Tasks
- StatsPublisher
- LatestValueTest
- StatsReader
- Crossings
- PerformanceLog
- procfs.py
- Changelog
- run.py
- WaveformItem
- ADDED Requirements
- Schedule
- Requirements
- test_run.py
- StatsTest
- ADDED Requirements
- Requirements
- .runsInRealTime
- Format.cpp
- LeakInjector
- ADDED Requirements
- FrontPanel.cpp
- Requirements
- SettingsLog
- Requirements
- StatsSample
- SoakDriver
- fillTrace
- ADDED Requirements
- Requirements
- ADDED Requirements
- ADDED Requirements
- WaveformTest
- Requirements
- Decisions
- Requirements
- Accumulator
- ADDED Requirements
- Requirements
- Proposal
- Decisions
- NonBlockingWriter
- ProcessMemory
- SignalPath.cpp
- ADDED Requirements
- Requirements
- ADDED Requirements
- SettingsTypes.h
- StatsPublisher.cpp
- machine.py
- Requirements
- Requirement: Known leak rate
- Requirement: Known leak rate
- Requirement: Flag values
- Monitor
- Proposal
- Tasks
- Tasks
- ChannelMeasurement
- Claude Code conversations
- OptionsTest
- Deployment
- Diagrams
- LiveTracker
- scope-monitor
- Proposal
- Tasks
- StageTimer.h
- RecordView

## God Nodes (most connected - your core abstractions)
1. `SettingsModel` - 67 edges
2. `SignalPath` - 64 edges
3. `Acquisition` - 61 edges
4. `ChannelSettings` - 47 edges
5. `FrontPanel` - 43 edges
6. `StatsPublisher` - 33 edges
7. `SignalGenerator` - 31 edges
8. `ChannelBuffers` - 29 edges
9. `FrameCounter` - 29 edges
10. `RecordProcessor` - 25 edges

## Surprising Connections (you probably didn't know these)
- `Phase 2a: signal core (24 December 2026)` --references--> `Acquisition`  [INFERRED]
  docs/CHANGELOG.md → app/src/acquisition/Acquisition.h
- `D1. Two worker threads, plus Qt's GUI and render threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `D3. One "latest value" triple buffer for everything else that crosses threads` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `D5. Object ownership` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase1-architecture-design/design.md → app/src/acquisition/Acquisition.h
- `5. Trigger and acquisition` --references--> `Acquisition`  [INFERRED]
  openspec/changes/archive/2026-12-24-phase2a-signal-core/design.md → app/src/acquisition/Acquisition.h

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Resource Monitor Sampling Pipeline** — docs_task_attach_launch, docs_task_os_counters, docs_task_sampler, docs_task_samples_csv, docs_task_threads_csv, docs_task_live_view, docs_task_report [EXTRACTED 1.00]
- **Samples-to-Pixels Waveform Pipeline** — docs_task_signal_generator, docs_task_ring_buffer, docs_task_acquisition, docs_task_decimator, docs_task_waveform_item [EXTRACTED 1.00]
- **Leak Detection Validation** — docs_task_leak_injector, docs_task_run_1_normal, docs_task_run_2_leak, docs_task_memory_growth_rate, docs_task_trust_your_tools [INFERRED 0.95]

## Communities (137 total, 20 thin omitted)

### Community 0 - "Readouts"
Cohesion: 0.10
Nodes (9): ChannelReadout, frequency, vpp, vrms, Readouts, m_channels, m_frameRate, m_framesAtStart (+1 more)

### Community 1 - "Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor"
Cohesion: 0.06
Nodes (69): Oscilloscope Front Panel + CPU & Memory Monitor — Execution Checklist, Checklist: Task 1 — Architecture & Design, Checklist: Task 3 — CPU & Memory Monitor, Checklist: Task 5 — Documentation, Diagrams & Logs, Checklist: Before the Final Review, Checklist: Task 2 — Front Panel App, Checklist: Fastest/Slowest Timebase Screenshots with --glitch, Checklist: Logging (+61 more)

### Community 2 - "SignalPath"
Cohesion: 0.09
Nodes (16): SignalPath, kWorkerStackSize, m_acquisition, m_acquisitionSettings, m_acquisitionThread, m_blockReady, m_buffers, m_elapsedBlocks (+8 more)

### Community 3 - "Architecture"
Cohesion: 0.09
Nodes (23): 10. Limitations, 11. Settled choices, 1. Platforms, 2.1 Front panel app (C++17 / QML), 2.2 Resource monitor (Python + psutil), 2. Components, 4.1 Signal generator, 4.2 Trigger (+15 more)

### Community 4 - "convo_log.py"
Cohesion: 0.13
Nodes (17): background_note(), both_clocks(), export(), hide_secrets(), main(), outside_code(), parse_time(), quote() (+9 more)

### Community 5 - "ChannelSettings"
Cohesion: 0.09
Nodes (10): ChannelSettings, m_amplitudeIndex, m_enabled, m_frequencyIndex, m_signalType, m_voltsPerDivIndex, ChannelSettings::signalTypeNames(), ChannelSettings::voltsPerDiv() (+2 more)

### Community 6 - "SignalGenerator"
Cohesion: 0.07
Nodes (20): SignalGenerator::skipBlock(), SignalGenerator, kGlitchFactor, kGlitchOffset, kGlitchPeriod, kNoiseFraction, kNoiseSize, kTableBytes (+12 more)

### Community 7 - "DisplayFrame"
Cohesion: 0.12
Nodes (11): DisplayFrame, columnPairs, pointCount, points, recordLength, sequence, timebaseIndex, triggered (+3 more)

### Community 8 - "ShapeNode"
Cohesion: 0.07
Nodes (14): PlotNode, axes, drawnRevision, grid, kGridLines, markerArrow, markerEdge, markerLine (+6 more)

### Community 9 - "ADDED Requirements"
Cohesion: 0.07
Nodes (26): ADDED Requirements, Purpose, Requirement: Auto mode, Requirement: Edge trigger at the set level, Requirement: Hold-off, Requirement: Normal mode, Requirement: Record length follows the timebase, Requirement: Records contain no breaks (+18 more)

### Community 12 - "RingBuffer"
Cohesion: 0.11
Nodes (6): RingBuffer, kMask, m_data, m_head, m_tail, RingBufferTest

### Community 13 - "Acquisition"
Cohesion: 0.07
Nodes (29): Acquisition, m_acquisitions, m_collecting, m_earliestFreeRun, m_earliestTrigger, m_historyStart, m_length, m_position (+21 more)

### Community 14 - "DecimatorTest"
Cohesion: 0.17
Nodes (3): decimate(), DecimatorTest, RecordView

### Community 15 - "Bench"
Cohesion: 0.11
Nodes (12): AcquisitionState, Armed, Auto, Stopped, Triggered, RecordSink, Bench, acquisition (+4 more)

### Community 16 - "Requirements"
Cohesion: 0.07
Nodes (26): Purpose, Requirement: Auto mode, Requirement: Edge trigger at the set level, Requirement: Hold-off, Requirement: Normal mode, Requirement: Record length follows the timebase, Requirement: Records contain no breaks, Requirement: Run and Stop (+18 more)

### Community 17 - "FrontPanelTest"
Cohesion: 0.14
Nodes (4): FrontPanelTest, m_engine, m_window, std

### Community 18 - "AcquisitionTest"
Cohesion: 0.08
Nodes (13): AcquisitionTest, Captured, beforeCentre, centre, consecutive, firstSample, length, start (+5 more)

### Community 19 - "ChannelBuffers"
Cohesion: 0.12
Nodes (9): Acquisition::releaseOldSamples(), ChannelBuffers, m_breakCount, m_breakIndex, m_breakPending, m_breaksSeen, m_droppedBlocks, m_rings (+1 more)

### Community 20 - "cli.py"
Cohesion: 0.17
Nodes (16): _duration(), _interval(), main(), Options, parse_arguments(), parse_time(), _threshold(), refused() (+8 more)

### Community 21 - "SettingsModel"
Cohesion: 0.08
Nodes (11): SettingsModel::noteChange(), SettingsModel, m_channels, m_revision, m_running, m_timebaseIndex, m_triggerFalling, m_triggerLevel (+3 more)

### Community 22 - "AcquisitionSettings"
Cohesion: 0.05
Nodes (34): EdgeTrigger, m_level, m_primed, m_rearmLevel, m_sign, AcquisitionSettings, edge, mode (+26 more)

### Community 23 - "Acquisition.cpp"
Cohesion: 0.21
Nodes (3): Acquisition::Acquisition(), Acquisition::process(), Acquisition::restart()

### Community 24 - "FrontPanel"
Cohesion: 0.10
Nodes (12): FrontPanel::checkForFrame(), FrontPanel::start(), FrontPanel, m_frameCounter, m_frameRateTimer, m_glitch, m_readouts, m_resultTimer (+4 more)

### Community 25 - "Options"
Cohesion: 0.09
Nodes (17): Options, error, glitch, helpText, leakKbPerMinute, logFile, logFileChosen, seed (+9 more)

### Community 27 - "ADDED Requirements"
Cohesion: 0.11
Nodes (17): ADDED Requirements, Purpose, Requirement: Glitch injection, Requirement: Identifiable generator thread, Requirement: Independent signal settings per channel, Requirement: Preset frequencies without drift, Requirement: Two channels paced to real time, Scenario: Amplitude out of range (+9 more)

### Community 28 - "Requirements"
Cohesion: 0.11
Nodes (17): Purpose, Requirement: Glitch injection, Requirement: Identifiable generator thread, Requirement: Independent signal settings per channel, Requirement: Preset frequencies without drift, Requirement: Two channels paced to real time, Requirements, Scenario: Amplitude out of range (+9 more)

### Community 29 - "LatestValue"
Cohesion: 0.13
Nodes (7): LatestValue, kFresh, kIndex, m_back, m_front, m_middle, m_slots

### Community 30 - "ADDED Requirements"
Cohesion: 0.12
Nodes (15): ADDED Requirements, Purpose, Requirement: Dropped blocks keep channels aligned, Requirement: Empty and full are distinguished, Requirement: Fixed memory, Requirement: Samples arrive intact and in order, Scenario: Buffer wraparound, Scenario: Concurrent access (+7 more)

### Community 31 - "Requirements"
Cohesion: 0.12
Nodes (15): Purpose, Requirement: Dropped blocks keep channels aligned, Requirement: Empty and full are distinguished, Requirement: Fixed memory, Requirement: Samples arrive intact and in order, Requirements, sample-buffering Specification, Scenario: Buffer wraparound (+7 more)

### Community 32 - "LeakInjector"
Cohesion: 0.14
Nodes (3): LeakInjector::start(), LeakInjector::LeakInjector(), LeakTest

### Community 33 - "Decisions"
Cohesion: 0.13
Nodes (14): 1. Layout and build, 2. Ring buffer: one per channel, joined by a pair, 3. 64-bit positions inside acquisition, 4. Generator, 5. Trigger and acquisition, 6. Decimator output, 7. Measurements, 8. Hand-offs and threads (+6 more)

### Community 34 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Accurate on clean signals, Requirement: Full-resolution input, Requirement: Limited update rate, Requirement: No reading without two periods, Scenario: Constant signal, Scenario: Exactly two periods (+6 more)

### Community 36 - "Requirements"
Cohesion: 0.13
Nodes (14): Purpose, Requirement: Accurate on clean signals, Requirement: Full-resolution input, Requirement: Limited update rate, Requirement: No reading without two periods, Requirements, Scenario: Constant signal, Scenario: Exactly two periods (+6 more)

### Community 37 - ".apply"
Cohesion: 0.15
Nodes (5): LiveTracker::liveNow(), describeSettings(), SettingsLog::SettingsLog(), otherThan(), SoakDriver::SoakDriver()

### Community 38 - "main.cpp"
Cohesion: 0.19
Nodes (6): fail(), logOptions(), logPlatform(), logRendering(), main(), QQuickWindow

### Community 39 - "StageTimer"
Cohesion: 0.11
Nodes (10): PerformanceLog::logSummary(), describe(), StageTimer, m_count, m_maximum, m_sum, Summary, averageUs (+2 more)

### Community 41 - "analysis.py"
Cohesion: 0.08
Nodes (36): fit(), Fit, growth(), Growth, live_fps(), memory_points(), MemoryPoints, _optional() (+28 more)

### Community 42 - "RecordProcessor"
Cohesion: 0.11
Nodes (13): RecordProcessor, decimationTime, frames, m_busyTime, m_lastInput, m_lastOutput, m_nextMeasurement, m_sequence (+5 more)

### Community 43 - "Design"
Cohesion: 0.05
Nodes (36): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Components, Context, D9. Frame rate means "is the display keeping up" (+28 more)

### Community 44 - "Run"
Cohesion: 0.10
Nodes (7): OwnUse, Run, run(), Signals, _utc_now(), Wake, Target

### Community 45 - "Decisions"
Cohesion: 0.15
Nodes (13): D10. Signals and measurements that can meet ±1%, D11. Stats transport: JSON lines on stdout, or a status file, D12. Monitor: single-threaded Python, D13. Changes from the reference architecture, D1. Two worker threads, plus Qt's GUI and render threads, D2. Lock-free single-producer/single-consumer ring buffer per channel, D3. One "latest value" triple buffer for everything else that crosses threads, D4. GUI thread versus render thread (+5 more)

### Community 46 - "ADDED Requirements"
Cohesion: 0.17
Nodes (11): ADDED Requirements, Purpose, Requirement: Bounded output in volts, Requirement: Extremes kept in every column, Requirement: Short records are drawn sample by sample, Scenario: Column boundaries, Scenario: Fewer samples than columns, Scenario: Longest record (+3 more)

### Community 47 - "Requirement: Extremes kept in every column"
Cohesion: 0.17
Nodes (11): Purpose, Requirement: Bounded output in volts, Requirement: Extremes kept in every column, Requirement: Short records are drawn sample by sample, Requirements, Scenario: Column boundaries, Scenario: Fewer samples than columns, Scenario: Longest record (+3 more)

### Community 48 - "Logger.cpp"
Cohesion: 0.09
Nodes (14): handleMessage(), levelName(), LogState, active, file, mutex, previousHandler, terminal (+6 more)

### Community 49 - "Record"
Cohesion: 0.18
Nodes (6): Record, channels, length, start, timebaseIndex, triggered

### Community 50 - "ADDED Requirements"
Cohesion: 0.12
Nodes (15): ADDED Requirements, Purpose, Requirement: Charts and statistics, Requirement: Events, Requirement: Leak verdict, Requirement: Own overhead, Requirement: Report from saved data, Scenario: Injected leak (+7 more)

### Community 51 - "ADDED Requirements"
Cohesion: 0.10
Nodes (19): ADDED Requirements, Purpose, Requirement: Constant drawing size, Requirement: Continuous redraw while running, Requirement: Graticule, Requirement: Scale matches the settings, Requirement: Trigger marker, Requirement: Waveform traces (+11 more)

### Community 52 - "FrameCounter"
Cohesion: 0.15
Nodes (7): FrameCounter, m_drawing, m_drawingStart, m_frames, m_interval, m_lastFrame, m_running

### Community 53 - "Panel: `app.log`"
Cohesion: 0.14
Nodes (14): Buffers and record sizes, Configuration and target, End of the run, Finding lines, Logs, Memory, every 10 seconds, Monitor: `monitor.log`, Panel: `app.log` (+6 more)

### Community 54 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 55 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 56 - "Requirements"
Cohesion: 0.10
Nodes (19): Purpose, Requirement: Constant drawing size, Requirement: Continuous redraw while running, Requirement: Graticule, Requirement: Scale matches the settings, Requirement: Trigger marker, Requirement: Waveform traces, Requirements (+11 more)

### Community 57 - "Performance"
Cohesion: 0.17
Nodes (12): All target metrics, Conclusions, Cost of the monitor, CPU: at risk, Fit on the target, Frame rate, Late-block warnings, Memory (+4 more)

### Community 58 - ".sample_all"
Cohesion: 0.11
Nodes (15): _clock(), LiveView, line(), trend(), _number(), RunFiles, Sample, sample_row() (+7 more)

### Community 59 - "Tasks"
Cohesion: 0.33
Nodes (5): 1. Architecture document, 2. Diagrams document, 3. Review readiness, Tasks, Workflow follow-up

### Community 60 - "StatsPublisher"
Cohesion: 0.11
Nodes (10): StatsPublisher, m_acquisitionsAtStart, m_framesAtStart, m_live, m_period, m_renderer, m_sequence, m_timer (+2 more)

### Community 62 - "StatsReader"
Cohesion: 0.15
Nodes (13): _number(), parse_line(), StatsFile, StatsReader, line(), test_endless_line_is_not_kept(), test_file_from_an_earlier_run(), test_file_that_appears_later() (+5 more)

### Community 63 - "Crossings"
Cohesion: 0.18
Nodes (9): Crossings, count, firstIndex, firstSquares, firstTime, lastIndex, lastSquares, lastTime (+1 more)

### Community 64 - "PerformanceLog"
Cohesion: 0.11
Nodes (10): PerformanceLog::logMemory(), PerformanceLog::start(), logFixedSizes(), PerformanceLog, m_droppedBlocks, m_memoryTimer, m_summaryTimer, PerformanceLog::PerformanceLog() (+2 more)

### Community 65 - "procfs.py"
Cohesion: 0.15
Nodes (20): count_open_files(), CpuMeter, Memory, parse_smaps_rollup(), parse_stat(), ProcessGone, _read(), read_memory() (+12 more)

### Community 66 - "Changelog"
Cohesion: 0.20
Nodes (10): 1-hour runs (26 and 27 December 2026), Changelog, Conversation log (28 December 2026), Final documents (28 December 2026), One-core run (29 December 2026), Phase 1: architecture and design (23 December 2026), Phase 2a: signal core (24 December 2026), Phase 2b: front panel screen (24 December 2026) (+2 more)

### Community 67 - "run.py"
Cohesion: 0.15
Nodes (5): _signal_name(), _start_logging(), read_available(), find_by_name(), TargetError

### Community 68 - "WaveformItem"
Cohesion: 0.14
Nodes (7): WaveformItem, m_axisColor, m_channel1Color, m_channel2Color, m_gridColor, m_panel, QML_ELEMENT

### Community 69 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Change reporting, Requirement: Channel and run settings, Requirement: Stepped settings, Requirement: Trigger settings, Scenario: Invalid value, Scenario: Level limit (+6 more)

### Community 70 - "Schedule"
Cohesion: 0.21
Nodes (9): Schedule, FakeClock, run(), test_an_hour_has_3600_samples_without_drift(), test_duration_that_is_no_multiple_of_the_interval(), test_late_sample_is_marked_and_does_not_delay_the_next(), test_shortest_interval_for_an_hour(), test_stall_beyond_the_end() (+1 more)

### Community 71 - "Requirements"
Cohesion: 0.13
Nodes (14): panel-settings Specification, Purpose, Requirement: Change reporting, Requirement: Channel and run settings, Requirement: Stepped settings, Requirement: Trigger settings, Requirements, Scenario: Invalid value (+6 more)

### Community 72 - "test_run.py"
Cohesion: 0.39
Nodes (13): app(), finish(), info(), monitor(), samples(), test_app_ends_by_itself(), test_attach_with_stats_file(), test_attached_app_exits() (+5 more)

### Community 73 - "StatsTest"
Cohesion: 0.22
Nodes (3): prepareFile(), replaceFile(), StatsTest

### Community 74 - "ADDED Requirements"
Cohesion: 0.14
Nodes (13): ADDED Requirements, Purpose, Requirement: Fixed window, Requirement: Frame-rate readout, Requirement: Measurement readouts, Requirement: Touch controls, Scenario: Closing a popup, Scenario: Less-used setting (+5 more)

### Community 75 - "Requirements"
Cohesion: 0.14
Nodes (13): panel-screen Specification, Purpose, Requirement: Fixed window, Requirement: Frame-rate readout, Requirement: Measurement readouts, Requirement: Touch controls, Requirements, Scenario: Closing a popup (+5 more)

### Community 76 - ".runsInRealTime"
Cohesion: 0.13
Nodes (3): StatsPublisher::beginPeriod(), FrontPanel::sendSettings(), SignalPathTest

### Community 77 - "Format.cpp"
Cohesion: 0.22
Nodes (11): ChannelSettings::amplitudeText(), ChannelSettings::frequencyText(), ChannelSettings::voltsPerDivText(), formatPreset(), formatValue(), scale(), Scaled, suffix (+3 more)

### Community 78 - "LeakInjector"
Cohesion: 0.15
Nodes (7): LeakInjector, m_elapsed, m_kbPerMinute, m_leaked, m_nextLogMs, m_timer, public

### Community 79 - "ADDED Requirements"
Cohesion: 0.12
Nodes (16): ADDED Requirements, Purpose, Requirement: Log file, Requirement: Memory record, Requirement: Once-per-second summary, Requirement: Settings changes, Requirement: Start-up record, Requirement: Warnings (+8 more)

### Community 80 - "FrontPanel.cpp"
Cohesion: 0.18
Nodes (5): FrontPanel::onFrameShown(), FrontPanel::onRunningChanged(), FrontPanel::pollResults(), FrontPanel::requestFrame(), FrontPanel

### Community 81 - "Requirements"
Cohesion: 0.12
Nodes (16): logging Specification, Purpose, Requirement: Log file, Requirement: Memory record, Requirement: Once-per-second summary, Requirement: Settings changes, Requirement: Start-up record, Requirement: Warnings (+8 more)

### Community 82 - "SettingsLog"
Cohesion: 0.16
Nodes (7): SettingsLog::logChanges(), NamedValue, name, value, SettingsLog, m_last, public

### Community 84 - "Requirements"
Cohesion: 0.12
Nodes (15): monitor-report Specification, Purpose, Requirement: Charts and statistics, Requirement: Events, Requirement: Leak verdict, Requirement: Own overhead, Requirement: Report from saved data, Requirements (+7 more)

### Community 85 - "StatsSample"
Cohesion: 0.15
Nodes (9): StatsSample, acquisitionsPerSecond, droppedBlocks, fps, live, renderer, running, sequence (+1 more)

### Community 86 - "SoakDriver"
Cohesion: 0.05
Nodes (29): SoakDriver::schedule(), SoakDriver::start(), SoakSequence::next(), SoakDriver, m_count, m_seed, m_sequence, m_step (+21 more)

### Community 87 - "fillTrace"
Cohesion: 0.20
Nodes (5): fillTrace(), PlotPoint, x, y, voltsToY()

### Community 88 - "ADDED Requirements"
Cohesion: 0.18
Nodes (10): ADDED Requirements, Purpose, Requirement: Glitch flag, Requirement: Separate render thread, Requirement: Start-up report, Scenario: Default start, Scenario: Flag given, Scenario: Software rendering (+2 more)

### Community 89 - "Requirements"
Cohesion: 0.14
Nodes (13): app-startup Specification, Purpose, Requirement: Flag values, Requirement: Glitch flag, Requirement: Separate render thread, Requirement: Start-up report, Requirements, Scenario: Default start (+5 more)

### Community 90 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Drift-free schedule, Requirement: Fresh app values only, Requirement: Late samples and gaps, Requirement: Limits, Requirement: Values per sample, Scenario: App hangs (+6 more)

### Community 91 - "ADDED Requirements"
Cohesion: 0.13
Nodes (14): ADDED Requirements, Purpose, Requirement: Destinations, Requirement: Live seconds, Requirement: Never blocking, Requirement: One line per second, Scenario: Before the first frame, Scenario: Normal running (+6 more)

### Community 93 - "Requirements"
Cohesion: 0.13
Nodes (14): monitor-sampling Specification, Purpose, Requirement: Drift-free schedule, Requirement: Fresh app values only, Requirement: Late samples and gaps, Requirement: Limits, Requirement: Values per sample, Requirements (+6 more)

### Community 94 - "Decisions"
Cohesion: 0.14
Nodes (13): 1. One thread, one wait, 2. Reading the target, 3. Schedule, 4. Launch, 5. App values, 6. Files and memory, 7. Verdict, 8. Installation (+5 more)

### Community 95 - "Requirements"
Cohesion: 0.13
Nodes (14): Purpose, Requirement: Destinations, Requirement: Live seconds, Requirement: Never blocking, Requirement: One line per second, Requirements, Scenario: Before the first frame, Scenario: Normal running (+6 more)

### Community 96 - "Accumulator"
Cohesion: 0.29
Nodes (5): Accumulator, kGroup, m_count, m_partial, m_total

### Community 97 - "ADDED Requirements"
Cohesion: 0.15
Nodes (12): ADDED Requirements, Purpose, Requirement: Choosing the target, Requirement: Clean stop, Requirement: Same process throughout, Requirement: Stats source, Scenario: Attached without a stats file, Scenario: Crash (+4 more)

### Community 98 - "Requirements"
Cohesion: 0.15
Nodes (12): monitor-target Specification, Purpose, Requirement: Choosing the target, Requirement: Clean stop, Requirement: Same process throughout, Requirement: Stats source, Requirements, Scenario: Attached without a stats file (+4 more)

### Community 99 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 100 - "Decisions"
Cohesion: 0.15
Nodes (12): 1. Structure, 2. Never blocking on stdout, 3. Stats line, 4. Soak sequence, 5. Leak, 6. Timing, 7. Logger, Context (+4 more)

### Community 101 - "NonBlockingWriter"
Cohesion: 0.24
Nodes (6): NonBlockingWriter, m_descriptor, m_isSocket, m_owned, m_rest, QByteArray

### Community 102 - "ProcessMemory"
Cohesion: 0.22
Nodes (6): parseSmapsRollup(), ProcessMemory, privateDirtyKb, rssKb, ussKb, readProcessMemory()

### Community 103 - "SignalPath.cpp"
Cohesion: 0.20
Nodes (6): SignalPath::SignalPath(), SignalPath::start(), SignalPath::stop(), SignalPath::AcquisitionThread, SignalPath::GeneratorThread, m_generator

### Community 104 - "ADDED Requirements"
Cohesion: 0.17
Nodes (11): ADDED Requirements, Purpose, Requirement: CSV files, Requirement: Description of the run, Requirement: Live view, Requirement: No run overwritten, Scenario: Folder used before, Scenario: Monitor killed (+3 more)

### Community 105 - "Requirements"
Cohesion: 0.17
Nodes (11): monitor-output Specification, Purpose, Requirement: CSV files, Requirement: Description of the run, Requirement: Live view, Requirement: No run overwritten, Requirements, Scenario: Folder used before (+3 more)

### Community 106 - "ADDED Requirements"
Cohesion: 0.17
Nodes (11): ADDED Requirements, Purpose, Requirement: Changes are logged, Requirement: Random changes, Requirement: Repeatable sequence, Scenario: After a stop, Scenario: Different seed, Scenario: Following a run (+3 more)

### Community 108 - "StatsPublisher.cpp"
Cohesion: 0.27
Nodes (7): StatsPublisher::publish(), StatsPublisher::start(), formatStats(), LiveTracker::LiveTracker(), oneDecimal(), m_writer, StatsPublisher::StatsPublisher()

### Community 109 - "machine.py"
Cohesion: 0.39
Nodes (4): _cpu_model(), describe(), _os_name(), qt_version()

### Community 110 - "Requirements"
Cohesion: 0.17
Nodes (11): Purpose, Requirement: Changes are logged, Requirement: Random changes, Requirement: Repeatable sequence, Requirements, Scenario: After a stop, Scenario: Different seed, Scenario: Following a run (+3 more)

### Community 111 - "Requirement: Known leak rate"
Cohesion: 0.20
Nodes (9): ADDED Requirements, Purpose, Requirement: Known leak rate, Requirement: Leaked total is logged, Scenario: Checking the monitor, Scenario: Default rate, Scenario: Growth is visible outside, Scenario: Late timer (+1 more)

### Community 112 - "Requirement: Known leak rate"
Cohesion: 0.20
Nodes (9): leak-injection Specification, Purpose, Requirement: Known leak rate, Requirement: Leaked total is logged, Requirements, Scenario: Checking the monitor, Scenario: Default rate, Scenario: Growth is visible outside (+1 more)

### Community 114 - "Requirement: Flag values"
Cohesion: 0.22
Nodes (8): ADDED Requirements, MODIFIED Requirements, Requirement: Flag values, Requirement: Start-up report, Scenario: Invalid value, Scenario: Optional leak rate, Scenario: Software rendering, Spec Delta

### Community 115 - "Monitor"
Cohesion: 0.12
Nodes (17): Build and run the tests, Build and test, Check the lock-free code for data races, Conversation log, Install, Log file, Monitor, Oscilloscope Front Panel (+9 more)

### Community 116 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 117 - "Tasks"
Cohesion: 0.25
Nodes (7): 1. Logger and options, 2. Measuring, 3. Stats, 4. Soak and leak, 5. Integration checks, Tasks, Workflow follow-up

### Community 118 - "Tasks"
Cohesion: 0.20
Nodes (9): 1. Project setup, 2. Buffers and hand-offs, 3. Signal generator, 4. Processing, 5. Acquisition, 6. Threads, 7. Integration checks, Tasks (+1 more)

### Community 119 - "ChannelMeasurement"
Cohesion: 0.40
Nodes (5): ChannelMeasurement, frequency, valid, vpp, vrms

### Community 120 - "Claude Code conversations"
Cohesion: 0.40
Nodes (4): Claude Code conversations, Format, How they are made, Secrets

### Community 122 - "Deployment"
Cohesion: 0.13
Nodes (15): 1. Build Qt for the target, 2. Build and copy the panel, 3. Run with EGLFS, 4. If the processor has no GPU, 5. Run the monitor on the target, Calculating CPU use, Collecting the monitor's numbers on the target, Deployment (+7 more)

### Community 123 - "Diagrams"
Cohesion: 0.33
Nodes (6): 1. Components, 2. One displayed frame, 3. Threads and ownership, 4. Acquisition states, 5. One monitor sample, Diagrams

### Community 124 - "LiveTracker"
Cohesion: 0.29
Nodes (4): LiveTracker::endPeriod(), LiveTracker, m_live, public

### Community 133 - "Proposal"
Cohesion: 0.25
Nodes (7): Capabilities, Impact, Modified Capabilities, New Capabilities, Proposal, What Changes, Why

### Community 135 - "Tasks"
Cohesion: 0.29
Nodes (6): 1. Core, 2. Run, 3. Report, 4. Integration checks, Tasks, Workflow follow-up

### Community 139 - "RecordView"
Cohesion: 0.24
Nodes (5): RecordView, first, firstSize, second, secondSize

## Knowledge Gaps
- **290 isolated node(s):** `frequency`, `vpp`, `vrms`, `m_channels`, `m_frameRate` (+285 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 1135 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **20 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Acquisition` connect `Acquisition` to `SignalPath`, `Bench`, `ChannelBuffers`, `AcquisitionSettings`, `Acquisition.cpp`, `Decisions`, `RecordProcessor`, `Decisions`, `Record`, `Proposal`, `Changelog`, `Tasks`?**
  _High betweenness centrality (0.146) - this node is a cross-community bridge._
- **Are the 7 inferred relationships involving `SettingsModel` (e.g. with `.apply()` and `FrontPanel::sendSettings()`) actually correct?**
  _`SettingsModel` has 7 INFERRED edges - model-reasoned connections that need verification._
- **What connects `frequency`, `vpp`, `vrms` to the rest of the system?**
  _290 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Readouts` be split into smaller, more focused modules?**
  _Cohesion score 0.09971509971509972 - nodes in this community are weakly interconnected._
- **Why does `SignalPath` connect `SignalPath` to `Acquisition`, `ChannelBuffers`, `AcquisitionSettings`, `FrontPanel`, `LatestValue`, `main.cpp`, `StageTimer`, `RecordProcessor`, `StatsPublisher`, `PerformanceLog`, `.runsInRealTime`, `FrontPanel.cpp`, `SignalPath.cpp`, `StatsPublisher.cpp`, `SignalPath.h`?**
  _High betweenness centrality (0.127) - this node is a cross-community bridge._
- **Are the 4 inferred relationships involving `SignalPath` (e.g. with `FrontPanel::start()` and `.neverStarted()`) actually correct?**
  _`SignalPath` has 4 INFERRED edges - model-reasoned connections that need verification._
- **Should `Candidate Tasks — Real-Time Oscilloscope Front Panel with CPU & Memory Monitor` be split into smaller, more focused modules?**
  _Cohesion score 0.06219918548685672 - nodes in this community are weakly interconnected._