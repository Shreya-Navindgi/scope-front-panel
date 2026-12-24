# Oscilloscope Front Panel

A real-time front panel for a simulated 2-channel oscilloscope, designed for a single-core ARM Cortex-A8 with 512 MB of RAM, and a tool that monitors its CPU and memory use.

**Status:** the signal core is built and tested: signal generation, sample buffers, trigger, decimation and measurements. The display, the application itself and the monitor come next.

- [Architecture](docs/ARCHITECTURE.md): components, threads, memory budget and data rates
- [Diagrams](docs/DIAGRAMS.md)

## Build and test

### What you need

- Linux (developed on Ubuntu 24.04 under WSL2)
- A C++17 compiler (developed with GCC 13.3)
- CMake 3.21 or later, and Ninja
- Qt 6.8 or later within Qt 6 (developed with 6.8.3)

On Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build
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

### Check the lock-free code for data races

This builds with ThreadSanitizer in `~/build/scope-tsan` and runs the ring buffer and latest-value tests, which share data between two threads:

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
| `tst_signalpath` | The real threads: names, priority, sample rate, results, clean shutdown |
