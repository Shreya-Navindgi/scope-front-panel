# Changelog

What was built in each phase, and what changed after each review. The dates are commit dates. The plans, requirements and task lists of phases 1 to 3 are in [openspec/changes/archive/](../openspec/changes/archive/).

**What "review" means here.** The review sessions with the reviewers named in the task were not held, because the reviewers see only the finished project. The reviews below are the author's own: reading each plan before it was built, and checking the results before the phase was closed.

## Phase 1: architecture and design (23 December 2026)

**Built** (`f7f15c3`)

- [ARCHITECTURE.md](ARCHITECTURE.md): components, threads, memory budget, data rates, assumptions and limitations
- [DIAGRAMS.md](DIAGRAMS.md): the five Mermaid diagrams

**Changed after review**

- The software-rendering risk was replaced by what was measured: WSLg renders on the GPU, but only if `GALLIUM_DRIVER=d3d12` is set. Soak runs therefore set it, and count only if the log names D3D12.
- Two questions were written down as open: whether to allow any signal frequency, and whether the fastest glitch screenshot may trigger on the spike.
- The missing preparation files were recorded as an assumption.
- While checking the diagrams, the source of the dropped-block count was corrected: the generator counts them, not the acquisition.

## Phase 2a: signal core (24 December 2026)

**Built** (`78ecfb5`)

- Ring buffers, signal generator, edge trigger, acquisition, decimation and measurements, on the `SignalGen` and `Acquisition` threads
- The CMake build, a ThreadSanitizer build, 8 test programs and the first README

**Changed after review**

- Both open questions were settled: signal frequencies are 1-2-5 presets only, and the fastest screenshot triggers on the spike.

**Found by testing and fixed**

- After a settings change in the middle of a record, the dropped record could still delay the next one by up to about a second at 100 ms/div.
- The ring buffer test failed under load because a counter in the test itself wrapped. The ring buffer was correct.
- ThreadSanitizer missed one kind of ring buffer fault, so a test was added for it.

## Phase 2b: front panel screen (24 December 2026)

**Built** (`202506e`)

- The `scope-panel` program: 800 × 480 window, custom waveform item, settings model, touch controls, readouts and `--glitch`
- 3 more test programs, one of which loads the real screen
- Screenshots at the [fastest](screenshots/fastest-10us-glitch.png) and [slowest](screenshots/slowest-100ms-glitch.png) timebase

**Changed while checking the result**

- Text uses grey smoothing, because the WSLg driver drew white text in yellow.
- The memory section gained a PC measurement, which was higher than the estimate for Qt and the graphics driver.

**Still open:** in one test run, a single click on CH1 did nothing. It worked in 6 repeats, and the cause was not found.

The review accepted the phase without further changes.

## Phase 2c: instrumentation (24 December 2026)

**Built** (`098553e`)

- Stats line once per second, `--soak`, `--seed`, `--inject-leak`, the log file and timings for each processing stage
- 6 more test programs, 17 in total

**Changed while checking the result**

- The 3-minute leak check measured 30 KB/min instead of about 50, because the panel's own memory moves in steps. An 8-minute run measured 52.4 KB/min with the leak and −5.7 KB/min without. The documents now warn against short leak runs.
- The stats file no longer starts empty, so a reader always finds one complete line.

The review accepted the phase without further changes.

## Phase 3: CPU and memory monitor (24 December 2026)

**Built** (`eb1df39`)

- The Python monitor: attach or launch, drift-free sampling, CSV files, live view, HTML report with PASS or FAIL, and 82 tests
- A [10-minute trial run](../runs/trial-10min/) with a leak, and the first part of [DEPLOYMENT.md](DEPLOYMENT.md)

**Changed while checking the result**

- The trial measured 245 KB/min instead of about 50, because the panel's memory jumped once by 1.6 MB. A run without a leak also failed. The report now names the largest step and gives the rate without it. The verdict still uses all data, and the threshold stayed at 20 KB/min.

**Changed after review** (`6b0dc46`)

- The review asked for the cause of the jump before any 1-hour run. It is Qt's window frame on Wayland desktops and not the panel's code. See [Limitations](ARCHITECTURE.md#10-limitations).
- A [20-minute run](../runs/no-leak-20min/) without a leak was added. It passed with −2.7 KB/min.
- The panel now writes its log into the run folder (`--log`).

## 1-hour runs (26 and 27 December 2026)

**Built** (`982db6c`)

- [Run 1](../runs/run1-normal/), normal: PASS, +2.1 KB/min
- [Run 2](../runs/run2-leak/), leak of 50 KB/min: FAIL as intended, +52.6 KB/min
- [PERFORMANCE.md](PERFORMANCE.md)

**Changed after review of phase 3**

- Both runs turn off Qt's window frame with `QT_WAYLAND_DISABLE_WINDOWDECORATION=1`. This removes the 1.6 MB step without touching the threshold.

**Changed after review of the runs**

- A limitation was added: noise can make the frequency readout too high. It showed 1.446 kHz on a noisy 1 kHz sine.

## Conversation log (28 December 2026)

**Built** (`9a96adc`)

- [tools/convo_log.py](../tools/convo_log.py) and a hook that keep the Claude Code conversations of this project in [convo/](../convo/)

**Changed after review**

- The export was limited to the sessions of this repository folder.

## Final documents (28 December 2026)

**Added** after comparing the repository with [CHECKLIST.pdf](CHECKLIST.pdf)

- This changelog and [LOGS.md](LOGS.md)
- [DEPLOYMENT.md](DEPLOYMENT.md): running the panel on the target with EGLFS, and without a GPU
- [PERFORMANCE.md](PERFORMANCE.md): reasons for the threshold, CPU by timebase, fit on the target, and all target metrics

**Found while writing them**

- With Qt's software renderer, the controls and readouts appear but the waveform does not. A target without a GPU needs a second drawing path, which is not built.

## One-core run (29 December 2026)

**Added**

- [Run 3](../runs/run3-single-core/), with the panel tied to one CPU core: PASS, +4.7 KB/min, at least 53.8 fps in every live second, no dropped blocks
- Its results in [PERFORMANCE.md](PERFORMANCE.md), in place of the note that this run was missing

**Renamed**

- The folder of run 3, from `run3-one-core` to `run3-single-core`, to match the task. The recorded files inside are unchanged and show the old name.

**Changed because of its results**

- Memory moved in a wider band than in run 1 (456 KB instead of 292 KB). The threshold stays at 20 KB/min, but its safety margin is now given as 1.6 times instead of 2.5 times.
