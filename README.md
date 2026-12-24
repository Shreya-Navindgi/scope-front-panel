# Oscilloscope Front Panel

A real-time front panel for a simulated 2-channel oscilloscope, designed for a single-core ARM Cortex-A8 with 512 MB of RAM, and a tool that monitors its CPU and memory use.

**Status:** the front panel runs, with live waveforms, controls, measurements, a once-per-second stats line, a log file, and soak and leak test modes. The monitor comes next.

- [Architecture](docs/ARCHITECTURE.md): components, threads, memory budget and data rates
- [Diagrams](docs/DIAGRAMS.md)

![The panel at 10 µs/div, triggered on a one-sample glitch](docs/screenshots/fastest-10us-glitch.png)

The same glitch at the slowest timebase, one sample in 1,000,000: [100 ms/div](docs/screenshots/slowest-100ms-glitch.png).

## Build and test

### What you need

- Linux (developed on Ubuntu 24.04 under WSL2)
- A C++17 compiler (developed with GCC 13.3)
- CMake 3.21 or later, and Ninja
- Qt 6.8 or later within Qt 6 (developed with 6.8.3), including Qt Quick
- OpenGL development files and an OpenGL driver

On Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build libgl1-mesa-dev
```

Install Qt 6.8.3 for desktop GCC with the [Qt online installer](https://www.qt.io/download-qt-installer). The build looks for it in `~/Qt/6.8.3/gcc_64`.

### Build and run the tests

From the repository folder:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

The build goes to `~/build/scope`, outside the repository. This keeps it fast even if the repository is on a Windows drive under WSL2. Building inside the repository is refused.

If Qt is somewhere else, give its location in the first command:

```bash
cmake --preset dev -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
```

To run one test with full output:

```bash
~/build/scope/tests/app/tst_acquisition
```

### Run the front panel

```bash
~/build/scope/app/scope-panel
```

Under WSL2, choose the GPU driver explicitly. Otherwise drawing may fall back to slow software rendering:

```bash
GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel
```

To see which driver is in use, check the `GL renderer` line in the [log](#log-file), or `renderer` in the stats line.

| Flag | Effect |
|---|---|
| `--glitch` | Adds a one-sample spike of 3 × the amplitude to channel 1 once per second |
| `--stats stdout` | Prints one status line per second (default) |
| `--stats file=<path>` | Keeps the newest status line in a file instead |
| `--stats off` | No status line |
| `--soak` | Changes a random setting every 2 to 5 seconds |
| `--seed <N>` | Seed of the soak sequence (default 1). The same seed gives the same changes |
| `--inject-leak [KB/min]` | Leaks memory on purpose, to test the monitor (50 if no value is given) |
| `--log <file>` | Log file (default `logs/scope-panel.log` in the current folder) |
| `--help`, `--version` | Print and exit |

**Controls:** the − and + buttons in the strip change volts/div, time/div and trigger level; hold them to repeat. Tap `CH1`, `CH2` or the trigger label for the other settings, and tap the plot to close.

**To see the glitch at 10 µs/div:** start with `--glitch`, set the trigger mode to Normal, raise the level to 2 V, and step the time down to 10 µs/div.

### Test modes

Operate the panel by itself, with a repeatable sequence of changes:

```bash
GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel --soak --seed 42
```

The same, with a leak of 50 KB per minute (1 KB = 1,024 bytes):

```bash
GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel --soak --seed 42 --inject-leak 50
```

A leak this small only stands out after about 8 minutes, because the panel's own memory use also moves by up to 200 KB. Do not start or stop other Qt programs during such a run ([why](docs/ARCHITECTURE.md#56-monitor)).

### Stats line

Once per second the panel writes one line of JSON:

```json
{"acq_per_s":59,"dropped_blocks":0,"fps":60,"live":true,"renderer":"D3D12 (Intel(R) Graphics)","seq":12,"state":"running","timebase_s_div":0.001}
```

| Field | Meaning |
|---|---|
| `seq` | Line number, from 1. A gap means lines were lost |
| `fps` | Frames shown per second |
| `live` | `true` if the panel ran at 2 ms/div or faster for the whole second |
| `state` | `running` or `stopped` |
| `timebase_s_div` | Seconds per division |
| `acq_per_s` | New records per second |
| `dropped_blocks` | Blocks of 4,096 samples lost since the start |
| `renderer` | Graphics driver in use |

If the program reading stdout is too slow, lines are dropped and the panel keeps running. To let another program read the newest line at any time, use a file in memory:

```bash
GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel --stats file=/dev/shm/scope-panel.json
```

### Log file

The log records the start-up configuration, buffer sizes, every settings change, once-per-second timings, memory use every 10 seconds, and warnings. Warnings also appear in the terminal. The log of the previous run is kept as `<name>.previous`.

```bash
grep scope.soak logs/scope-panel.log      # changes made by the soak mode
grep scope.memory logs/scope-panel.log    # memory use
grep -E ' (WARN|ERROR)' logs/scope-panel.log
```

### Check the lock-free code for data races

This builds with ThreadSanitizer in `~/build/scope-tsan` and runs the ring buffer, latest-value and stage timer tests, which share data between two threads:

```bash
cmake --preset tsan
cmake --build --preset tsan
ctest --preset tsan
```

### What the tests cover

| Test | Checks |
|---|---|
| `tst_ringbuffer` | Wraparound, counters passing 2³², full, empty, two threads, dropped blocks |
| `tst_latestvalue` | The newest value wins, and values are never mixed between threads |
| `tst_generator` | Exact peaks, no drift, noise level, glitch spacing |
| `tst_trigger` | Rising and falling edges at the set level, noise, single-sample spikes |
| `tst_acquisition` | Normal and Auto modes, hold-off, Run/Stop, settings changes, dropped blocks |
| `tst_decimator` | Spikes kept at every timebase, short records, column boundaries |
| `tst_measurements` | Vpp, Vrms and frequency within ±1%, and no reading below two periods |
| `tst_settings` | 1-2-5 steps and limits of every setting, trigger level rules, change reporting |
| `tst_waveform` | Volts and time to pixels, short and decimated records, fixed point count |
| `tst_frontpanel` | The real screen, without a display: size, every control, popups, readouts |
| `tst_options` | Defaults, every flag, and rejected values |
| `tst_logger` | Line format, thread names, previous log, QML warnings, memory figures |
| `tst_stagetimer` | Count, average and maximum, with two threads |
| `tst_stats` | Line format, `live` rule, full and closed pipes, complete lines in file mode |
| `tst_soak` | Same changes for the same seed, 2 to 5 s apart, and every step a real change |
| `tst_leak` | The requested rate, late timers, and growth visible in the process's memory |
| `tst_signalpath` | The real threads: names, priority, sample rate, results, clean shutdown |
