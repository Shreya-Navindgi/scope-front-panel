# Tasks

## 1. Project setup

- [x] 1.1 Add `CMakeLists.txt`, `CMakePresets.json` (`dev` in `~/build/scope`, `tsan` in `~/build/scope-tsan`) and an empty `scope_core` library with warnings enabled; verify `cmake --preset dev` and the build succeed, and that an in-source build is refused
- [x] 1.2 Create `README.md` with an overview, dependencies and a build-and-test section covering a different Qt location; verify every documented command runs as written

## 2. Buffers and hand-offs

- [x] 2.1 Add shared constants, timebase and frequency preset tables, and settings types; verify compile-time checks for 13 timebases, 13 even whole-sample periods, and the memory-budget sizes
- [x] 2.2 Implement `RingBuffer`; verify `tst_ringbuffer` passes for wraparound, indexes crossing 2^32, full, empty, and two-thread producer/consumer
- [x] 2.3 Implement `ChannelBuffers` with aligned drops, drop count and break position; verify `tst_ringbuffer` covers one channel full, recovery, and several breaks before a read
- [x] 2.4 Implement `LatestValue`; verify `tst_latestvalue` passes for newest-value and two-thread cases
- [x] 2.5 Run the two-thread tests in the `tsan` build; verify no data races are reported, and that a deliberately weakened memory order is caught before being reverted

## 3. Signal generator

- [x] 3.1 Implement block generation for sine, square and noisy sine; verify `tst_generator` passes for exact peaks, identical periods over a long run, noise statistics, amplitude limits and frequency change
- [x] 3.2 Add glitch injection; verify `tst_generator` finds exactly 3 spikes, 1,000,000 samples apart, on channel 1 only, and none by default

## 4. Processing

- [x] 4.1 Implement the decimator; verify `tst_decimator` passes for spikes at first, last and boundary positions at every timebase, 100-sample records, uneven lengths, and records split across the buffer end
- [x] 4.2 Implement measurements; verify `tst_measurements` is within ±1% for every preset and timebase pair with two or more periods, not valid for every pair with fewer, and correct for exactly two periods at different starting points

## 5. Acquisition

- [x] 5.1 Implement the edge trigger with hysteresis; verify `tst_trigger` passes for rising and falling at the level, noise at the level, and a single-sample spike
- [x] 5.2 Implement the acquisition engine with Normal, Auto, hold-off, Run/Stop and settings changes; verify `tst_acquisition` covers every transition in the state diagram, the 100,000-sample limit and non-overlapping records
- [x] 5.3 Handle breaks and sample release; verify `tst_acquisition` shows that no record spans a break and that the 100 ms/div record works across a buffer and a counter wrap

## 6. Threads

- [x] 6.1 Implement the `SignalGen` and `Acquisition` threads and `SignalPath`; verify `tst_signalpath` confirms names, nice value, sample rate, zero drops, correct readings, and clean shutdown from each state

## 7. Integration checks

- [x] 7.1 Clone the repository's working state to a new folder on the Linux filesystem and follow only the README; verify the build has no warnings and all tests pass
- [x] 7.2 Compare the code with `docs/ARCHITECTURE.md` sections 3, 4 and 6; verify sizes, names and rules match, and report any difference instead of changing either side silently
- [x] 7.3 Run `graphify update .` and verify it finishes and the graph contains the new source files

## Workflow follow-up

- Record the change in `CHANGELOG.md` when Phase 4 documentation starts, or earlier if reviewers ask.
- Archive this change after review.
