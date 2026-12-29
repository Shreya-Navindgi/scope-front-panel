# Oscilloscope Front Panel

A real-time front panel for a simulated 2-channel oscilloscope, designed for a single-core ARM Cortex-A8 with 512 MB of RAM, and a tool that monitors its CPU and memory use.

**Status:** the front panel runs, with live waveforms, controls, measurements, a once-per-second stats line, a log file, and soak and leak test modes. The monitor records CPU, memory and frame rate for up to an hour and reports whether memory grows. All three 1-hour test runs are done: the normal run and the run on one CPU core passed the memory check, and the run with a leak on purpose failed it, as intended.

- [Architecture](docs/ARCHITECTURE.md): components, threads, memory budget and data rates
- [Diagrams](docs/DIAGRAMS.md)
- [Deployment](docs/DEPLOYMENT.md): plan for the target with EGLFS, without a GPU, and with the monitor (untested)
- [Performance](docs/PERFORMANCE.md): results of the 1-hour runs, the leak limit, and fit on the target
- [Logs](docs/LOGS.md): log excerpts with explanations
- [Changelog](docs/CHANGELOG.md): what was built and changed in each phase
- [1-hour normal run](runs/run1-normal/): PASS, memory growth of 2.1 KB/min
- [1-hour leak run](runs/run2-leak/): FAIL as intended, 52.6 KB/min measured with 50 injected
- [1-hour run on one core](runs/run3-single-core/): PASS, memory growth of 4.7 KB/min, at least 53.8 fps
- [Conversations](convo/): how this project was built with Claude Code
- [Trial run](runs/trial-10min/): 10 minutes with a leak injected on purpose
- [Check run](runs/no-leak-20min/): 20 minutes without a leak

![The panel at 10 µs/div, triggered on a one-sample glitch](docs/screenshots/fastest-10us-glitch.png)

The same glitch at the slowest timebase, one sample in 1,000,000: [100 ms/div](docs/screenshots/slowest-100ms-glitch.png).

## Build and test

### What you need

- Linux (developed on Ubuntu 24.04 under WSL2)
- A C++17 compiler (developed with GCC 13.3)
- CMake 3.21 or later, and Ninja
- Qt 6.8 or later within Qt 6 (developed with 6.8.3), including Qt Quick
- OpenGL development files and an OpenGL driver
- For the monitor: Python 3.12 or later, and Linux 5.4 or later

On Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build libgl1-mesa-dev python3-venv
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

A leak this small needs a run of well over 8 minutes, because the panel's own memory also moves in steps: usually up to 200 KB, and at most once 1.6 MB ([why](docs/ARCHITECTURE.md#10-limitations)). The monitor's report names the largest step. Do not start or stop other Qt programs during such a run ([why](docs/ARCHITECTURE.md#56-monitor)).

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

## Monitor

### Install

From the repository folder. The virtual environment goes outside the repository, like the build:

```bash
python3 -m venv ~/build/monitor-venv
source ~/build/monitor-venv/bin/activate
pip install -r monitor/requirements.txt
pip install -e monitor
```

Then run `monitor`, or `python -m monitor`, in a terminal where the environment is active.

### Run

Start the panel under the monitor. This is the trial run in [runs/trial-10min](runs/trial-10min/), with a leak on purpose, so the expected result is FAIL:

```bash
monitor --duration 10m --interval 1s --warmup 2m --out runs/my-trial/ -- \
    env GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel --soak --seed 42 --inject-leak 50
```

Or attach to a panel that is already running. Its frame rate is then read from a file:

```bash
GALLIUM_DRIVER=d3d12 ~/build/scope/app/scope-panel --stats file=/dev/shm/scope-panel.json
monitor --name scope-panel --stats-file /dev/shm/scope-panel.json --duration 10m
```

The run ends after the duration, on Ctrl+C, or when the panel exits. A panel that the monitor started is stopped at the end; one it attached to keeps running.

| Option | Meaning |
|---|---|
| `--pid <PID>`, `--name <NAME>`, `-- <COMMAND>` | What to monitor. Give exactly one |
| `--stats-file <PATH>` | The panel's status file, when attached |
| `--duration <TIME>` | At most `60m` (default) |
| `--interval <TIME>` | `100ms` to `10s` (default `1s`) |
| `--warmup <TIME>` | Left out of the leak check (default `5m`) |
| `--leak-threshold <KB/MIN>` | Faster memory growth is a FAIL (default 20) |
| `--out <DIR>` | Folder for the results (default `runs/<date and time>`). A folder with a run in it is refused |
| `--log <FILE>` | Log file (default `monitor.log` in the results folder) |
| `--no-live` | No live view |

For the 1-hour runs, give the panel `--log` with the same folder, so that its log is kept with the results. These are the commands of the three recorded runs. To repeat them, change the folder names, because the monitor refuses a folder that already has a run in it:

```bash
monitor --duration 60m --interval 1s --out runs/run1-normal/ -- \
    env GALLIUM_DRIVER=d3d12 QT_WAYLAND_DISABLE_WINDOWDECORATION=1 \
    ~/build/scope/app/scope-panel --soak --seed 42 --log runs/run1-normal/app.log

monitor --duration 60m --interval 1s --out runs/run2-leak/ -- \
    env GALLIUM_DRIVER=d3d12 QT_WAYLAND_DISABLE_WINDOWDECORATION=1 \
    ~/build/scope/app/scope-panel --soak --seed 42 --inject-leak 50 --log runs/run2-leak/app.log

monitor --duration 60m --interval 1s --out runs/run3-single-core/ -- \
    env GALLIUM_DRIVER=d3d12 QT_WAYLAND_DISABLE_WINDOWDECORATION=1 taskset -c 0 \
    ~/build/scope/app/scope-panel --soak --seed 42 --log runs/run3-single-core/app.log
```

In the third command, `taskset -c 0` keeps the panel on one CPU core, as on the target. That run was recorded in a folder named `run3-one-core` and renamed afterwards, so its own files still show the old name.

`QT_WAYLAND_DISABLE_WINDOWDECORATION=1` turns off Qt's window frame, which can add a one-time 1.6 MB memory step and cause a false FAIL ([details](docs/ARCHITECTURE.md#10-limitations)).

Use `1s` for long runs. The panel reports its frame rate once per second, so longer intervals miss some values, and much shorter ones add load.

The exit code is 0 for a complete or interrupted run, whatever the leak verdict, 3 if the panel ended by itself, 1 if something failed, and 2 for wrong options.

### Results

| File | Content |
|---|---|
| `report.html`, `charts.png` | PASS or FAIL, charts, statistics, events, and the monitor's own CPU and memory |
| `samples.csv` | One row per sample |
| `threads.csv` | CPU per thread and sample |
| `monitor.log` | Configuration, target, late and missed samples, flush times |
| `app-stderr.log` | Error output of the panel, if the monitor started it |
| `command.txt`, `machine.txt` | The exact command, and the computer it ran on |
| `run.json` | Settings, events and end of the run, for the report |

In `samples.csv`:

- 100% `proc_cpu_pct` is one core, so a process with several threads can exceed it. 100% `sys_cpu_pct` is all cores.
- 1 MB is 1,048,576 bytes.
- The `app_...` columns and `timebase_s_div` are empty if the panel sent nothing new for 2.5 seconds. CPU is empty in the first sample.
- `late_ms` is how long after its due time the sample was taken.

To create the report again from the files, for example if the monitor was killed:

```bash
python -m monitor.report runs/my-trial
```

### Run the monitor's tests

```bash
pytest tests/monitor
```

They take about half a minute. They cover the schedule with a simulated clock (an hour without drift, late samples, gaps), CPU calculation, stats lines and stale data, the growth fit without the warm-up, option limits, and short real runs that end, crash, stall or are interrupted.

## Panel tests in detail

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

## Conversation log

[convo/](convo/) holds the Claude Code conversations of this project as Markdown, one file per session. A hook in [.claude/settings.json](.claude/settings.json) runs [tools/convo_log.py](tools/convo_log.py) after every response and at the end of a session, so the current file stays up to date. Text that looks like a secret is hidden, but check the files before committing them. [convo/README.md](convo/README.md) describes the format and how to export older sessions.
