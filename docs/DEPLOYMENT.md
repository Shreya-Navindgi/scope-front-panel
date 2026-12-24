# Deployment

How to run on the target device. So far this covers only the monitor. Running the panel with EGLFS follows in a later phase.

## Collecting the monitor's numbers on the target

Python may not exist on the target. Everything the monitor records about the panel comes from text files in `/proc`, so a small C++ or shell program can collect the same numbers. It should write the same `samples.csv` and `threads.csv`. Copy those to a PC and create the report there:

```bash
python -m monitor.report <folder>
```

Without a `run.json` file in the folder, the report uses the default warm-up (5 minutes) and threshold (20 KB per minute).

### Where each number comes from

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

### Calculating CPU use

```
CPU % = (ticks now − ticks before) ÷ ticks per second ÷ seconds between the two reads × 100
```

- 100% means one core. The target has only one, so process CPU cannot exceed 100% there.
- Ticks per second come from `sysconf(_SC_CLK_TCK)`, usually 100. One tick in a 1-second sample is therefore 1%.
- Measure the seconds with `clock_gettime(CLOCK_MONOTONIC)`. The wall clock can jump.

### Rules to keep

- **Thread and program names can contain spaces and brackets.** Look for the *last* `)` in a `stat` line and count from there: the next value is field 3.
- **Sample k is due at start + k × interval.** Wait for that absolute time with `clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, ...)`. Never wait "one interval from now", because the delays add up.
- **Check the start time in every sample.** If it changed, the process ID belongs to another program.
- **A file that cannot be opened** usually means that the process or thread has just ended.
- **Run as the same user as the panel, or as root.** Otherwise `smaps_rollup` and `fd` are not readable.
- **Write to memory or fast storage, and flush every 10 seconds.** An SD card can stall for longer than one interval.

`smaps_rollup` needs Linux 4.14 or later, built with `CONFIG_PROC_PAGE_MONITOR`. Without it, add up the same values from `/proc/<pid>/smaps`, which costs more CPU, or fall back to `VmRSS` in `/proc/<pid>/status`, which includes shared library pages.

### Quick check with a shell

This prints RSS, USS and thread count once:

```bash
pid=$(pidof scope-panel)
awk '/^Rss:/ {rss=$2} /^Private_(Clean|Dirty):/ {uss+=$2} END {print "RSS", rss, "KB, USS", uss, "KB"}' /proc/$pid/smaps_rollup
grep Threads /proc/$pid/status
```
