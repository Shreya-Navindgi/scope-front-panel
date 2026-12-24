# monitor-output Specification

## Purpose

Defines what a run leaves behind and what is shown while it runs.

## Requirements

### Requirement: CSV files
`samples.csv` SHALL start with the columns `t_s, timestamp, proc_cpu_pct, sys_cpu_pct, rss_mb, uss_mb, pss_mb, threads, open_handles, sys_avail_mb, app_fps, app_state, timebase_s_div`, followed by any extra columns. `threads.csv` SHALL have `t_s, tid, thread_name, cpu_pct`. 1 MB SHALL be 1,048,576 bytes. Both SHALL be written during the run and flushed at least every 10 seconds.

#### Scenario: Monitor killed
- **WHEN** the monitor is killed
- **THEN** at most the last 10 seconds of data are missing

### Requirement: No run overwritten
The monitor SHALL refuse an `--out` folder that already contains a run.

#### Scenario: Folder used before
- **WHEN** the folder contains `samples.csv`
- **THEN** the monitor says so and exits without starting anything

### Requirement: Description of the run
The folder SHALL contain `command.txt` with the exact command, `machine.txt` with CPU, cores, RAM, GPU renderer, OS and Qt version, and `monitor.log` with the configuration, the target, late samples, gaps and flush times. Unknown values SHALL be named as unknown.

#### Scenario: No stats line
- **WHEN** no stats line gave a renderer
- **THEN** `machine.txt` says that the GPU renderer is unknown

### Requirement: Live view
On a terminal, the monitor SHALL show the current values and the trend of the last 60 seconds for CPU, memory and fps. Its memory use SHALL NOT grow with the length of the run.

#### Scenario: Output redirected
- **WHEN** output does not go to a terminal
- **THEN** no control characters are written
