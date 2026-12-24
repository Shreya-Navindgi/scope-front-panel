# Design

## Context

`docs/ARCHITECTURE.md` (sections 2.1, 3 and 5) fixes the components, the threads and the rendering approach. The signal core offers `SignalPath` with `frames()` and `measurements()`, each a `LatestValue` with a single reader. This document covers only what those leave open.

Checked on the development machine: `glxinfo` reports `D3D12 (Intel(R) Graphics)` when `GALLIUM_DRIVER=d3d12` is set.

## Goals / Non-Goals

**Goals:**
- Settings and geometry logic are plain C++ that can be tested without a window.
- QML holds layout and which popup is open, and nothing else.
- Nothing is allocated per frame by our own code.

**Non-Goals:**
- Vertical position controls, or drawing records that were never captured.
- Tuning for the target. That needs the target or phase 4's single-core run.

## Decisions

### 1. Structure

| Part | Content |
|---|---|
| `src/control/SettingsModel`, `ChannelSettings` | Settings, steps, limits, texts. Qt Core only |
| `src/view/WaveformGeometry` | Volts to pixels, as plain functions |
| `src/view/WaveformItem` | Scene-graph nodes; runs in sync |
| `src/view/Readouts`, `FrameCounter` | Measurement texts and fps |
| `src/view/FrontPanel` | Owns `SignalPath`, settings and readouts, and connects them. The one object given to QML |
| `qml/` | `Main.qml` and small controls |

`scope_core` keeps no GUI dependency; the settings model joins it. A second library, `scope_ui`, holds the view and QML, so a test can load the real screen. `main.cpp` only parses flags, logs and starts.

The controls are built from `Rectangle`, `Text` and `TapHandler`. **Rejected:** Qt Quick Controls, which adds libraries to a memory budget whose largest item is already Qt.

### 2. Settings model

- All stepped settings are stored as an index into a table, so an invalid value cannot be represented and stepping is adding ±1.
- Amplitude also uses 1-2-5 steps. The architecture gives only its range.
- The trigger level is stored in volts, because the trigger compares volts. Each step moves to the next multiple of 0.1 division. If a V/div or source change would put it off screen, it is limited to ±4 divisions, so the marker is always visible.
- Default: channel 1 sine 1 kHz, 1 V; channel 2 square 1 kHz, 2 V; both 1 V/div; 1 ms/div; Auto, rising, channel 1, 0 V. A `--glitch` spike then reaches 3 V, above both signals and still on screen.
- Every change emits its property's signal and then `changed()`. `FrontPanel` answers `changed()` by sending a snapshot to each worker.

### 3. Frame flow

1. `frameSwapped` is emitted on the render thread. A direct connection increments the atomic frame counter.
2. A queued connection reaches the waveform item on the GUI thread. If a new frame is waiting (`LatestValue::hasNew()`), it marks itself for update. If running, it requests the next frame with `QQuickWindow::update()`.
3. During sync, `updatePaintNode()` takes the newest frame and fills the vertices.

So geometry is uploaded only when data or scale changes, while redraws continue at every refresh. The architecture lists this as an assumption about `QQuickWindow::update()`, so it is checked first with Qt's upload log. If it fails, the documented fallback is to upload every frame.

A record can be finished just as Stop is pressed, when no more frames are requested. The 200 ms readout timer therefore also checks for a waiting frame.

### 4. Geometry

- x of sample *i* in a short record is *i* × 800 / length, which puts the trigger sample at the centre. A decimated column's two points share one x.
- The frame carries its own timebase. x is scaled around the centre by frame timebase ÷ current timebase, so the trace matches the label in Stop and until the first record at a new timebase arrives.
- Points sit at pixel centres, which keeps 1 px lines sharp.
- The item clips to the plot, so steep edges keep their slope. Clamping values would bend them.
- A switched-off channel's node is blocked, not removed, so memory stays fixed.
- The trigger arrow has a dark edge, so it can be seen on top of a solid trace.
- Graticule and marker use fewer than 60 vertices, well inside the 4,096-byte allowance.

### 5. Readouts

- A precise 200 ms timer reads the newest measurements, giving at most 5 updates per second. Text is formatted in C++ with three significant digits, or four for frequency.
- fps is the `frameSwapped` count over measured time, once per second. When stopped, no number is shown: updating it would itself draw a frame, and the number would flicker between 0 and 1.

### 6. Start-up

- `QSG_RENDER_LOOP=threaded` is set before Qt starts, unless the user already set it.
- The render loop in use is found by checking which thread emits `sceneGraphInitialized`. The GL renderer string is read there too, since the context is current on that thread.
- `QSG_DISTANCEFIELD_ANTIALIASING=gray` is set the same way. With Qt's default subpixel smoothing, the D3D12 driver drew white text yellow and cyan text red; software rendering did not.
- OpenGL is requested explicitly, because the target has OpenGL ES 2.0.

### 7. Tests

| Test | Covers |
|---|---|
| `tst_settings` | Every step table, limits, trigger level rules, change reporting |
| `tst_waveform` | Pixel positions, padding, time and voltage scaling |
| `tst_frontpanel` | The real QML loads without warnings at 800 × 480; taps reach the model; readouts work. Uses the offscreen platform and software renderer, so it needs no display |

The software renderer cannot draw custom geometry, so real rendering is checked by running the app and by the screenshots.

## Risks / Trade-offs

- **[`QQuickWindow::update()` might re-upload geometry]** → Checked first; fallback above.
- **[Frame pacing under WSLg may be irregular]** → The measured fps is reported as it is. It says little about the target.
- **[When stopped, readouts can come from a record up to 200 ms older than the trace]** → Follows from measuring at most 5 times per second. Signals are steady, so only a trace with a glitch can show the difference.
- **[Any settings change restarts the capture, so 100 ms/div can take over a second to show]** → Known behaviour of the signal core.
