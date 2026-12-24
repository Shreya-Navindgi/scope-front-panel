# Proposal

## Why

The front panel needs a proven signal path before any screen is built on it: trigger, decimation and measurement errors are far easier to find in unit tests than on a moving display. This change builds that path from `docs/ARCHITECTURE.md`, with the unit tests Task 2 requires.

## What Changes

- Add a C++17 / CMake project using Qt 6.8.3 (Core and Test only), built in `~/build/scope`.
- Add a signal core library containing:
  - one fixed-size, lock-free ring buffer per channel, with blocks dropped on both channels together
  - a signal generator on a thread named `SignalGen`: sine, square and noisy sine at 1-2-5 preset frequencies, with an optional once-per-second glitch
  - edge trigger, Normal and Auto modes, hold-off and Run/Stop on a thread named `Acquisition`
  - min/max decimation to at most 1,600 points per channel
  - Vpp, Vrms and frequency measurements
  - the three-slot "latest value" hand-off that `ARCHITECTURE.md` specifies, needed here to pass settings in and results out
- Add Qt Test unit tests for all of the above.
- Add `README.md` with a build-and-test section.

Out of scope: QML, windows and rendering; the `scope-panel` executable and its command-line flags, so `--glitch` exists here as a generator setting; settings model, soak driver, leak injector, stats publisher, logger and per-stage timings; the monitor.

## Capabilities

### New Capabilities

- `signal-generation`: simulated two-channel signals, their presets, pacing and glitch injection
- `sample-buffering`: fixed-memory transfer of samples between threads, including behaviour when full
- `triggered-acquisition`: edge trigger, modes, hold-off, Run/Stop and record capture
- `waveform-decimation`: reduction of a record to screen resolution without hiding spikes
- `waveform-measurement`: Vpp, Vrms and frequency, and when they are valid

### Modified Capabilities

None. There are no existing specs.

## Impact

- **New code**: `CMakeLists.txt`, `CMakePresets.json`, `app/src/`, `tests/app/`, `README.md`.
- **Dependencies**: Qt 6.8 Core and Test, CMake 3.21 or later, Ninja, and a C++17 compiler.
- **Documents**: `docs/ARCHITECTURE.md` stays the reference. `design.md` lists the details it leaves open and how they are settled here; none contradicts it.
- **Next change (2b)**: builds the settings model, waveform item, QML and executable on this library.
