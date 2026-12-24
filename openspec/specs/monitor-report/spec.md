# monitor-report Specification

## Purpose

Turns the data of a run into an answer: is the panel fast enough, and does it leak?

## Requirements

### Requirement: Charts and statistics
The HTML report SHALL show CPU, memory and frame rate on one time axis; minimum, mean, 95th percentile and maximum of CPU and frame rate; and memory at the start, after warm-up, at its peak and at the end. Frame-rate statistics SHALL use live seconds only and count each stats line once.

#### Scenario: Panel stopped for a while
- **WHEN** the panel was stopped during the run
- **THEN** those seconds do not lower the frame-rate statistics

### Requirement: Leak verdict
Growth SHALL be the slope of a least-squares line through USS after `--warmup` (5 minutes by default), in KB per minute. The report SHALL say FAIL if it is above `--leak-threshold` (20 by default) and PASS otherwise. It SHALL also give the slope of private dirty memory. If memory changed by 100 KB or more between two samples, it SHALL give the largest such step and the rate without it, for information only. With less than 2 minutes of data after warm-up there SHALL be no verdict.

#### Scenario: Warm-up excluded
- **WHEN** memory rises by 50 MB during warm-up and is flat afterwards
- **THEN** growth is 0 and the result is PASS

#### Scenario: Injected leak
- **WHEN** the panel leaks 50 KB per minute and the threshold is 20
- **THEN** the result is FAIL

#### Scenario: One large step
- **WHEN** memory jumps once by 1.5 MB during a slow leak
- **THEN** the verdict uses all data, and the report also gives the step, its time, and the rate without it

### Requirement: Events
The report SHALL list the end of the run and its reason, late samples and gaps, with their times.

#### Scenario: Undisturbed run
- **WHEN** no sample was late or missed
- **THEN** the report says so

### Requirement: Own overhead
The report SHALL give the monitor's own CPU, as a share of one core, and memory during sampling, against the target of less than 2%.

#### Scenario: Reading the report
- **WHEN** a run has ended
- **THEN** the report shows whether the target was met

### Requirement: Report from saved data
It SHALL be possible to create the report again from the files of a run.

#### Scenario: Monitor killed
- **WHEN** a run was cut short and has CSV files but no report
- **THEN** a report can still be made, and it says which information is missing
