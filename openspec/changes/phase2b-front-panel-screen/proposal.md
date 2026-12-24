# Proposal

## Why

The signal core works but nothing shows it. This change puts it on screen: the 800 × 480 front panel that the task asks to see live, and that the soak runs will later measure.

## What Changes

- Add the `scope-panel` executable (C++17, Qt Quick) with a fixed 800 × 480 window and a `--glitch` flag.
- Add a custom waveform item: one 1 px line strip and a distinct colour per channel, a 10 × 8 graticule and a trigger-level marker, drawn with scene-graph geometry of constant size.
- Add a C++ settings model with 1-2-5 stepping and limits, exposed to QML through properties and signals.
- Add QML controls in the 80 px strip, with in-scene popups for less-used settings.
- Add readouts over the plot: Vpp, Vrms and frequency per channel, and frames per second.
- Log the renderer, platform plugin, scene-graph backend, render loop and screen size at start-up.
- Add unit tests for the settings model and the waveform geometry, and a test that loads the whole screen.
- Add screenshots at the fastest and slowest timebase with `--glitch`.

Out of scope, for phase 2c: stats output, `--soak`, `--seed`, `--inject-leak`, `--stats`, the log file and per-stage timings.

## Capabilities

### New Capabilities

- `waveform-display`: how captured records, the graticule and the trigger level appear on the plot, and when the display redraws
- `panel-settings`: the instrument's settings, their steps and limits, and how changes take effect
- `panel-screen`: window size, touch controls and readouts
- `app-startup`: command-line flags and the start-up report

### Modified Capabilities

None.

## Impact

- **New code**: `app/src/main.cpp`, `app/src/control/`, `app/src/view/`, `app/qml/`, three tests in `tests/app/`.
- **Changed code**: `LatestValue` gains a check for a waiting value; `Constants.h` gains the V/div and amplitude steps; CMake files.
- **Dependencies**: Qt Quick, QML and GUI, all part of the Qt 6.8.3 installation in use. The ThreadSanitizer build still needs only Qt Core and Test.
- **Documents**: `README.md`, `docs/ARCHITECTURE.md` (status and checked assumptions), `docs/screenshots/`.
