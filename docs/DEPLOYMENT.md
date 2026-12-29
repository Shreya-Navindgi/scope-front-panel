# Deployment

How to run the panel and collect the monitor's numbers on the target: a single-core ARM Cortex-A8 at 1 GHz (TI AM335x class) with 512 MB of RAM, an OpenGL ES 2.0 GPU and an 800 × 480 touch display.

**This is a plan. Nothing here has run on a target board.** Building for ARM and running on a board were outside the task.

| Part | Status |
|---|---|
| Building Qt and the panel for ARM | **Untested.** Follows Qt's documentation |
| EGLFS, display and touch settings | **Untested.** Follows Qt's documentation |
| Panel without a GPU | **Tested on the PC only:** Qt's software renderer does not show the waveform |
| Reading the numbers from `/proc` | Fields checked against a real process on the PC. **Untested on ARM** |
| CPU and memory on the target | **Not measured.** See [Fit on the target](PERFORMANCE.md#fit-on-the-target) |

## 1. Build Qt for the target

You need:

- **A cross-compiler and a sysroot** (the target's headers and libraries) for ARMv7 with hardware floating point, for example from the board's Yocto SDK. The sysroot needs the EGL, OpenGL ES 2.0, GBM, libdrm, libinput, libudev and fontconfig development files.
- **The Qt 6.8.3 source code.**
- **Qt 6.8.3 for the PC**, the one the [README](../README.md#what-you-need) installs. Its tools run during the build, so the versions must match.

Start from the example toolchain file in [Configure an Embedded Linux Device](https://doc.qt.io/qt-6.8/configure-linux-device.html). Set the compiler and sysroot paths, and use these flags for the Cortex-A8:

```cmake
set(QT_COMPILER_FLAGS "-mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard")
```

Then, in an empty build folder (`~/qt-src` is the Qt source, `~/qt6-arm` the result on the PC, `/usr/local/qt6` its place on the target):

```bash
~/qt-src/configure -release -opengl es2 -submodules qtdeclarative \
    -nomake examples -nomake tests \
    -qt-host-path ~/Qt/6.8.3/gcc_64 \
    -extprefix ~/qt6-arm -prefix /usr/local/qt6 \
    -- -DCMAKE_TOOLCHAIN_FILE=$HOME/toolchain-cortexa8.cmake
cmake --build . --parallel
cmake --install .
```

Before building, check that the summary says **yes** for EGL, OpenGL ES 2.0, EGLFS GBM, LinuxFB, and libinput or evdev. Without them the panel cannot show a picture or react to touch.

## 2. Build and copy the panel

From the repository folder. `qt-cmake` uses the same toolchain file again:

```bash
~/qt6-arm/bin/qt-cmake -S . -B ~/build/scope-arm -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build ~/build/scope-arm --target scope-panel
rsync -a ~/qt6-arm/ root@<board>:/usr/local/qt6/
scp ~/build/scope-arm/app/scope-panel root@<board>:/usr/local/bin/
```

The build stops with an error if the lock-free code would need locks on the chosen processor. Qt no longer includes fonts, so the target needs at least one, found through fontconfig or in the folder named by `QT_QPA_FONTDIR`.

## 3. Run with EGLFS

EGLFS draws straight to the display, without a desktop. It makes the panel's window fill the screen, and the panel is laid out for exactly 800 × 480. The panel needs no second window, because its popups are drawn inside the first.

```bash
export QT_QPA_PLATFORM=eglfs
export QT_QPA_EGLFS_INTEGRATION=eglfs_kms
export QT_QPA_EGLFS_KMS_CONFIG=/etc/scope-panel/kms.json
export QT_QPA_EGLFS_HIDECURSOR=1
/usr/local/bin/scope-panel --stats file=/dev/shm/scope-panel.json --log /var/log/scope-panel.log
```

| Variable | Purpose |
|---|---|
| `QT_QPA_PLATFORM=eglfs` | Selects EGLFS |
| `QT_QPA_EGLFS_INTEGRATION=eglfs_kms` | Uses the kernel's display interface (KMS/DRM) |
| `QT_QPA_EGLFS_KMS_CONFIG` | File with the display settings, see below |
| `QT_QPA_EGLFS_HIDECURSOR=1` | No mouse pointer |
| `QT_QPA_EGLFS_PHYSICAL_WIDTH`, `..._HEIGHT` | Size of the display in millimetres, if it is not detected |
| `QT_QPA_EGLFS_SWAPINTERVAL` | Frames wait for this many display refreshes. The default of 1 gives 60 fps on a 60 Hz display. 2 should give 30 fps and is the first thing to try if the CPU is too busy |
| `QT_LOGGING_RULES="qt.qpa.*=true"` | Detailed messages about display and input, for finding problems |

`GALLIUM_DRIVER` and `QT_WAYLAND_DISABLE_WINDOWDECORATION` are only for the PC. Leave them out.

The user running the panel needs access to `/dev/dri/*` and `/dev/input/event*`, and no other program, such as Weston, may be using the display.

### Display

`/etc/scope-panel/kms.json`. The device and output names differ between boards. The log shows them with `QT_LOGGING_RULES="qt.qpa.eglfs.kms=true"`:

```json
{
  "device": "/dev/dri/card0",
  "hwcursor": false,
  "outputs": [ { "name": "LVDS1", "mode": "800x480" } ]
}
```

### Touch

- **libinput** is used by default if Qt was built with it, and finds the touchscreen by itself. If touches land in the wrong place, `QT_QPA_LIBINPUT_TOUCH_MATRIX` corrects them.
- **evdev** is the alternative. Select it with `QT_QPA_EGLFS_NO_LIBINPUT=1` and, if needed, name the device and rotation:

  ```bash
  export QT_QPA_EVDEV_TOUCHSCREEN_PARAMETERS=/dev/input/event0:rotate=180
  ```

All buttons are at least 40 × 40 pixels. Whether that is comfortable depends on the size of the real display.

### Known risk: the graphics driver

The AM335x has a PowerVR SGX530 GPU. TI supplies its driver, and it has to match the kernel. In a [TI forum thread](https://e2e.ti.com/support/processors-group/processors/f/processors-forum/1423409/processor-sdk-am335x-am335x-ti-sgx-ddk-um-weston-qt-5-15), a developer got Qt 5.15 with EGLFS working on such a board only after correcting the driver setup. Qt 6.8 on this GPU is unconfirmed. Before anything else, run a small Qt Quick example on the board.

### First checks on the board

1. The log says `platform plugin: eglfs`, `render loop: threaded`, and a `GL renderer` that is the GPU.
2. The frame rate is steady, and `dropped_blocks` stays 0.
3. Every button reacts where it is touched.
4. A 10-minute run without a leak, then one hour, with the numbers collected as described in section 5.

## 4. If the processor has no GPU

EGLFS needs a GPU. Without one, `QT_QPA_PLATFORM=linuxfb` with `QT_QPA_FB_DRM=1` puts the picture on the display, and the CPU has to draw it. There are three ways. All were considered, and the first two were tried on the PC on 28 December 2026 at the default settings, for a few seconds each:

| Way | Picture on the PC | Panel CPU on the PC | On the target |
|---|---|---:|---|
| Qt's software renderer (`QT_QUICK_BACKEND=software`) | **Controls and readouts only. No waveform, grid or trigger marker** | 11% | Not usable as it is |
| OpenGL in software (Mesa `llvmpipe`) | Complete, 60 fps | 53% | Far too slow for one Cortex-A8 core |
| Qt's software renderer plus a second way to draw the waveform | Not built | – | **Recommended** |
| *For comparison: with the GPU* | *Complete, 60 fps* | *17%* | |

Qt's software renderer ignores custom scene-graph geometry, which is how the panel draws its plot. The panel reports about 60 fps in this mode although the waveform is missing, so **the frame rate alone does not show the problem**. In the log, the `GL renderer` line is missing.

**What has to be added for a target without a GPU:**

- Draw the plot into one 800 × 400 image that is allocated at start-up, and show that image. With 4 bytes per pixel it takes 1.28 MB. The decimated points can be used as they are, because each pixel column already has its minimum and maximum.
- Redraw only when a new record or setting arrives, and at most 30 times per second. The image alone would otherwise mean moving 77 MB/s at 60 fps.
- Measure again. The frame rate target may not be reachable at the fast timebases.

Signal processing, controls, logging and the monitor would not change.

## 5. Run the monitor on the target

There are two ways:

- **Without Python (recommended):** a small program reads the same numbers from `/proc`, as described below. It is not written yet.
- **With Python:** the monitor itself runs if the image has Python 3.12 or later and `psutil`. `matplotlib` is needed only for the report. Without it, the run ends with an error after sampling, but the CSV files are complete. Copy the folder to a PC and create the report there. On the PC the monitor uses about 0.5% of a core. It will use clearly more of a Cortex-A8, so check its own CPU use before trusting the results.

  ```bash
  monitor --name scope-panel --stats-file /dev/shm/scope-panel.json --duration 60m --no-live --out /tmp/run-target
  ```

  `/tmp` is often in memory there. One hour of data takes about 4 MB with the panel's log.

### Collecting the monitor's numbers on the target

Python may not exist on the target. Everything the monitor records about the panel comes from text files in `/proc`, so a small C++ or shell program can collect the same numbers. It should write the same `samples.csv` and `threads.csv`. Copy those to a PC and create the report there:

```bash
python -m monitor.report <folder>
```

Without a `run.json` file in the folder, the report uses the default warm-up (5 minutes) and threshold (20 KB per minute).

#### Where each number comes from

`<pid>` is the panel's process ID and `<tid>` a thread ID, which is the name of a folder in `/proc/<pid>/task/`.

| Number | File | Field |
|---|---|---|
| Process CPU time | `/proc/<pid>/stat` | 14 (user) + 15 (system), in clock ticks |
| Start time, to recognise the process | `/proc/<pid>/stat` | 22, in clock ticks after boot |
| Thread count | `/proc/<pid>/status` | `Threads` (also field 20 of `stat`) |
| Thread name | `/proc/<pid>/task/<tid>/stat` | 2, in brackets, at most 15 characters |
| Thread CPU time | `/proc/<pid>/task/<tid>/stat` | 14 + 15 |
| RSS, PSS | `/proc/<pid>/smaps_rollup` | `Rss`, `Pss`, in KB |
| USS | `/proc/<pid>/smaps_rollup` | `Private_Clean` + `Private_Dirty` |
| Private dirty memory | `/proc/<pid>/smaps_rollup` | `Private_Dirty` |
| Open files | `/proc/<pid>/fd/` | Number of entries |
| System CPU | `/proc/stat` | First line: share of time that is not `idle` or `iowait` |
| Available memory | `/proc/meminfo` | `MemAvailable` |
| Frame rate, state, timebase | File given with `--stats file=<path>` | JSON, see the [README](../README.md#stats-line) |

#### Calculating CPU use

```
CPU % = (ticks now − ticks before) ÷ ticks per second ÷ seconds between the two reads × 100
```

- 100% means one core. The target has only one, so process CPU cannot exceed 100% there.
- Ticks per second come from `sysconf(_SC_CLK_TCK)`, usually 100. One tick in a 1-second sample is therefore 1%.
- Measure the seconds with `clock_gettime(CLOCK_MONOTONIC)`. The wall clock can jump.

#### Rules to keep

- **Thread and program names can contain spaces and brackets.** Look for the *last* `)` in a `stat` line and count from there: the next value is field 3.
- **Sample k is due at start + k × interval.** Wait for that absolute time with `clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, ...)`. Never wait "one interval from now", because the delays add up.
- **Check the start time in every sample.** If it changed, the process ID belongs to another program.
- **A file that cannot be opened** usually means that the process or thread has just ended.
- **Run as the same user as the panel, or as root.** Otherwise `smaps_rollup` and `fd` are not readable.
- **Write to memory or fast storage, and flush every 10 seconds.** An SD card can stall for longer than one interval.

`smaps_rollup` needs Linux 4.14 or later, built with `CONFIG_PROC_PAGE_MONITOR`. Without it, add up the same values from `/proc/<pid>/smaps`, which costs more CPU, or fall back to `VmRSS` in `/proc/<pid>/status`, which includes shared library pages.

#### Quick check with a shell

This prints RSS, USS and thread count once:

```bash
pid=$(pidof scope-panel)
awk '/^Rss:/ {rss=$2} /^Private_(Clean|Dirty):/ {uss+=$2} END {print "RSS", rss, "KB, USS", uss, "KB"}' /proc/$pid/smaps_rollup
grep Threads /proc/$pid/status
```
