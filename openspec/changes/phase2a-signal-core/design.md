# Design

## Context

`docs/ARCHITECTURE.md` (sections 3, 4 and 6) already fixes the threads, buffer sizes, hand-offs, trigger rules, decimation and measurement approach. This document covers only what it leaves open. The repository contains no code yet.

Checked on the development machine: CMake 3.28, Ninja, GCC 13.3, and Qt 6.8.3 Core and Test in `~/Qt/6.8.3/gcc_64`. The repository is on `/mnt/c`; `~/build` is on ext4.

## Goals / Non-Goals

**Goals:**
- Trigger, decimation and measurement logic runs without threads or clocks, so tests are exact and repeatable.
- Threads are thin wrappers around that logic.
- Buffer sizes in code are checked against the memory budget at compile time.

**Non-Goals:**
- Proving target performance. Tests check behaviour, not speed.
- Handling arbitrary signal frequencies.

## Decisions

### 1. Layout and build

```
CMakeLists.txt            project, Qt lookup, tests
CMakePresets.json         dev and tsan presets
app/CMakeLists.txt        scope_core static library
app/src/acquisition/      RingBuffer, ChannelBuffers, SignalGenerator, Trigger, Acquisition, worker threads
app/src/processing/       Decimator, Measurements
app/src/common/           LatestValue, Settings, Timebase and preset tables
tests/app/                one Qt Test executable per component
```

This is the structure the task suggests, minus the folders later changes need. A library, not an executable, lets the tests and the future app link the same code.

- The `dev` preset builds in `~/build/scope` with Ninja, as RelWithDebInfo, with Qt from `~/Qt/6.8.3/gcc_64`. Another Qt location can be passed with `-DCMAKE_PREFIX_PATH`.
- CMake stops with a clear message if asked to build inside the source tree.
- Only Qt Core and Test are linked, so this change cannot depend on a display.

### 2. Ring buffer: one per channel, joined by a pair

`RingBuffer` handles one channel. `ChannelBuffers` holds two and is the only type the threads use:

- **Writing:** it offers space for a block only if *both* rings have it, so channels cannot diverge.
- **Reading:** available samples are the smaller of the two fill levels, because the producer publishes one channel before the other.
- **Reading a record:** a record may cross the end of the storage, so it is presented as up to two contiguous parts. Decimator and measurements accept both parts, which avoids a copy.
- **Memory order:** each side publishes its index with release and reads the other's with acquire. Indexes sit on separate cache lines.
- A constructor argument sets the starting index, so tests can begin just below 2³².

**Breaks:** when a block is dropped, indexes do not move. Before publishing the next accepted block, the producer stores its position and then increments a break count. Any consumer that sees the new block also sees the break. If several breaks happen before the consumer looks, it uses the latest and discards everything earlier, which is always safe.

### 3. 64-bit positions inside acquisition

Ring indexes stay 32-bit as designed, but comparing them only works for distances below 2³¹ samples, or 36 minutes. In Normal mode with no trigger, the last record can be older than that. Acquisition therefore widens positions to 64 bits as it consumes samples. They stay on one thread, so they need no atomics.

*Alternative:* 64-bit atomics in the ring. Slower on a 32-bit Cortex-A8, and a change to the agreed design.

### 4. Generator

- **Sine:** a 4,096-step cosine table with linear interpolation, starting at the peak. The table position advances with whole-number arithmetic and resets each period. This keeps every period identical and avoids integer division, which Cortex-A8 lacks in hardware.
- **Square:** +A for the first half of the period, −A for the second.
- **Noise:** 65,536 precomputed Gaussian values, adjusted to zero mean and unit deviation, read from a pseudo-random offset per block with a fixed seed. The level is 5% of amplitude. `ARCHITECTURE.md` gives no figure; 5% is visible on screen without hiding the signal.
- **Glitch:** +3A at sample 500,000 and every 1,000,000 samples after that. If its block is dropped, that glitch is lost.
- **Pacing:** block *k* is due at start + *k* × 4.096 ms. A late thread catches up block by block. Blocks that do not fit are counted as dropped, while signal phase and glitch timing still advance, as with real hardware.

Block generation is separate from the thread, so tests can generate samples without waiting.

### 5. Trigger and acquisition

An `Acquisition` engine consumes samples from `ChannelBuffers` and returns completed records. The `Acquisition` thread waits on the semaphore, reads the newest settings and runs the engine.

- **Eligible edge:** half a record of unbroken history exists before it, that history starts after the previous record ends, and at least 16,667 samples have passed since the previous trigger. After a triggered record this is exactly the hold-off in `ARCHITECTURE.md`. It also prevents overlap when moving between free-run and triggered records.
- **Hysteresis is tracked on every sample**, including during hold-off. Otherwise an edge just after hold-off could be missed.
- **Auto timeout** counts samples searched since the trigger was re-armed. The edge test comes first, so an edge on the 100,000th sample wins.
- **Free-run records** are the latest full record of samples and follow the same spacing rule.
- **`Triggered`** lasts until hold-off ends, matching the state diagram.
- **Release:** the consumer keeps the latest 1,000,000 samples, plus the start of any record still being processed.

### 6. Decimator output

The output is a plain array of 1,600 floats per channel with a point count. A flag says whether points are column pairs or plain samples. If a column's minimum and maximum are the same sample, the value appears twice, which keeps two points per column.

### 7. Measurements

Two passes:

1. Minimum, maximum, mean and AC level. Vpp comes from this pass.
2. Crossings of the mean, with hysteresis of 20% of the AC RMS level. Squares are summed between crossings in the same pass.

- **Both directions are tracked, and the one with more crossings is used.** A record of exactly two periods, centred on a rising trigger, contains only one usable rising crossing but two falling ones. In a prototype over 1,200 valid records, rising-only wrongly gave no reading for 8; using both directions gave none, with no false readings below two periods.
- **Validity:** at least two same-direction crossings, and a record at least twice the measured period.
- **Mean as the crossing level:** the midpoint of minimum and maximum would move to the signal's peak when a 3× glitch is present, and frequency would fail.
- **Precision:** single-precision sums in groups of 1,024 are added to a double, which stays accurate over 1,000,000 samples with little slow double arithmetic.
- **Rate limit:** counted as 200,000 samples between measurements.

### 8. Hand-offs and threads

`LatestValue<T>` is the triple buffer from `ARCHITECTURE.md`. It carries generator settings, acquisition settings, display frames and measurements. Compile-time checks keep each type within its budget: 12,864 bytes per frame, 64 per measurement set and 128 per settings snapshot.

`SignalPath` owns the buffers and both threads. It starts them, and stops them in the documented order: generator, wake acquisition, join both. Threads set their object name and a 256 KB stack before starting; `Acquisition` sets its own nice value of 5. A trial confirmed that all three settings take effect here.

If setting the nice value fails, the thread continues and reports a warning, since results are still correct.

### 9. Testing

| Test | Covers |
|---|---|
| `tst_ringbuffer` | Wraparound, indexes near 2³², full, empty, two threads, both-channel drop, break position |
| `tst_latestvalue` | Newest value wins, no torn values across two threads |
| `tst_generator` | Exact peaks, presets, no drift, noise statistics, glitch spacing |
| `tst_trigger` | Rising and falling at the level, hysteresis, spike |
| `tst_acquisition` | Normal and Auto, 100,000-sample limit, hold-off, no overlap, Stop, settings change, breaks |
| `tst_decimator` | Spike at every kind of position, short records, column boundaries, uneven lengths, wrapped records |
| `tst_measurements` | All preset and timebase pairs, exactly two periods, too few periods, constant signal |
| `tst_signalpath` | Real threads: names, priority, rate, correct readings, clean shutdown |

- Only `tst_signalpath` depends on real time, and it runs for about 2 seconds.
- The two-thread tests also run under ThreadSanitizer, from a separate build in `~/build/scope-tsan`. On this machine it crashes at start-up unless address randomisation is turned off, so CTest runs those tests through `setarch -R`. `tst_signalpath` is left out, because Qt's own libraries are not instrumented and could cause false reports.
- `tests/app/tsan.supp` hides one false report: on a busy machine, the way Qt Test stops its own watchdog thread looks like a race.
- ThreadSanitizer forgets accesses made a full lap of the ring ago, so it cannot see a producer that overwrites samples still being read. `twoThreadsShortLaps` touches one sample per block to keep each lap within its memory.

## Risks / Trade-offs

- **[x86 hides memory-ordering mistakes that would appear on ARM]** → ThreadSanitizer checks the ordering rules, not just the outcome. Running on ARM remains a target-side check.
- **[`tst_signalpath` could fail on a heavily loaded machine]** → The ring has 1.1 s of slack, and rate checks allow for scheduling delay.
- **[A generator change mid-record mixes two signals]** → One record's readings may be wrong for that moment. The next record is correct. Acquisition is not told about generator changes, as real hardware would not be.
- **[±1% is proven only for the preset frequencies]** → Accepted. Presets are the final choice, as `ARCHITECTURE.md` records.
