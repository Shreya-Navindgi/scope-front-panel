# monitor-sampling Specification

## Purpose

Defines when samples are taken and what each value means, so that an hour of data can be trusted.

## Requirements

### Requirement: Limits
`--duration` SHALL accept up to 60 minutes and `--interval` 100 ms to 10 s (1 s by default). Values outside SHALL be refused with a message that names the limit.

#### Scenario: Too long
- **WHEN** `--duration 61m` is given
- **THEN** the monitor states the 60-minute limit and exits without starting anything

### Requirement: Drift-free schedule
Sample k SHALL be due at t0 + k × interval on the monotonic clock, whatever the delay of earlier samples. A 60-minute run at 1 s SHALL give 3600 ± 1 samples.

#### Scenario: Full hour
- **WHEN** every sample takes some time and wakes slightly late
- **THEN** 3600 ± 1 samples are taken and lateness does not add up

### Requirement: Late samples and gaps
A sample later than 10% of the interval SHALL be marked as late. Slots that have passed completely SHALL be recorded as a gap and SHALL NOT be made up.

#### Scenario: Long stall
- **WHEN** the monitor is held up for 3.5 intervals
- **THEN** one sample is taken, the missed slots are recorded as one gap, and the next sample is due on the original grid

### Requirement: Values per sample
Each sample SHALL contain process CPU, CPU per thread with its name, RSS, USS, PSS, private dirty memory, thread count, open files, system CPU and available memory. 100% process or thread CPU SHALL mean one core. CPU SHALL be calculated from the change in CPU time and the measured time between samples. It SHALL be blank in the first sample.

#### Scenario: Two busy threads
- **WHEN** two threads each use a full core
- **THEN** process CPU is about 200% and each thread about 100%

### Requirement: Fresh app values only
A sample SHALL include the newest stats line only if its sequence number changed within the last 2.5 seconds; otherwise the app columns SHALL be blank.

#### Scenario: App hangs
- **WHEN** no new sequence number arrives for more than 2.5 seconds
- **THEN** the app columns are blank until a new one arrives

#### Scenario: Old stats file
- **WHEN** the stats file was left by an earlier run and does not change
- **THEN** its values are never used
