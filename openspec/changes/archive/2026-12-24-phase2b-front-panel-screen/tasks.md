# Tasks

## 1. Settings

- [x] 1.1 Add V/div and amplitude step tables and `LatestValue::hasNew()`; verify `tst_latestvalue` covers it, in the `tsan` build too
- [x] 1.2 Implement the settings model; verify `tst_settings` passes for every table, both limits, trigger level steps and limits, invalid values, change signals and revision

## 2. Display

- [x] 2.1 Implement the volts-to-pixels functions; verify `tst_waveform` passes for scale, centre, padding to 1,600 points, 100-sample and decimated records, and timebase scaling
- [x] 2.2 Implement the waveform item with traces, graticule and trigger marker; verify by a screenshot of the running app
- [x] 2.3 Implement the frame flow; verify with Qt's upload log that a redraw without new data uploads no waveform geometry, or switch to the documented fallback
- [x] 2.4 Implement the frame counter and readouts; verify `tst_frontpanel` shows measured values, and `---` with too few periods

## 3. Screen and application

- [x] 3.1 Build the control strip and popups; verify `tst_frontpanel` loads the screen at 800 × 480 without QML warnings, and that taps change every setting
- [x] 3.2 Add `main.cpp` with `--glitch` and the start-up report; verify the log shows the renderer, platform, backend, render loop and screen size, and that an unknown flag exits non-zero
- [x] 3.3 Update `README.md` with how to run the panel; verify each documented command as written

## 4. Integration checks

- [x] 4.1 Build in `~/build/scope` and run all tests, and the `tsan` build; verify no warnings and no failures
- [x] 4.2 Run with `GALLIUM_DRIVER=d3d12`; verify the window is 800 × 480, the renderer is D3D12, rendering is threaded, and record fps at fast and slow timebases and in Stop
- [x] 4.3 Take screenshots at 10 µs/div and 100 ms/div with `--glitch` into `docs/screenshots/`; verify the spike is visible in both
- [x] 4.4 Update `docs/ARCHITECTURE.md` with the status and the assumptions checked here; compare it with the code and report any difference
- [x] 4.5 Run `graphify update .`; verify the graph contains the new C++ files (graphify does not read QML)

## Workflow follow-up

- Commit when everything passes.
- Archive this change when the user asks.
