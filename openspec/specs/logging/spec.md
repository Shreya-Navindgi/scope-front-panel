# logging Specification

## Purpose

Keeps a record of a run that explains what the panel did and why a number changed, without affecting what is being measured.

## Requirements

### Requirement: Log file
The application SHALL write its log to the file given by `--log`, by default `logs/scope-panel.log` under the current folder. Each line SHALL have a UTC timestamp, level, category, thread name and message. The log of the previous run SHALL be kept under another name.

#### Scenario: Unusable path
- **WHEN** the file given with `--log` cannot be opened
- **THEN** the application prints an error and exits with a non-zero code

#### Scenario: Default path not writable
- **WHEN** no `--log` is given and the default file cannot be opened
- **THEN** the application warns on the terminal and runs without a log file

### Requirement: Start-up record
The log SHALL begin with the configuration, the size of every buffer allocated at start-up, and the record length and number of drawn points for each timebase.

#### Scenario: Reading a log later
- **WHEN** someone opens the log of a finished run
- **THEN** they can tell which flags, versions, renderer and buffer sizes it used

### Requirement: Settings changes
Every settings change SHALL be logged with its old and new value, whoever made it.

#### Scenario: Timebase change
- **WHEN** the timebase changes
- **THEN** the log shows both values and the new record length

### Requirement: Once-per-second summary
Once per second the log SHALL give the count, average and maximum of block generation, trigger search, decimation, measurement and frame times, and the latest decimation input and output sizes. Nothing SHALL be logged per sample, block, record or frame at info level.

#### Scenario: Amount of logging
- **WHEN** the panel runs for one minute without settings changes
- **THEN** the log grows by about one summary line per second plus the memory lines

### Requirement: Memory record
Every 10 seconds the log SHALL give the application's resident memory (RSS), unique memory (USS) and the written part of the unique memory.

#### Scenario: Leak run
- **WHEN** a leak is injected
- **THEN** successive memory lines show USS rising

### Requirement: Warnings
Dropped blocks, generation falling behind real time, dropped stats lines, and warnings from Qt and QML SHALL be logged as warnings, and also shown on the terminal if that is possible without waiting. Repeated conditions SHALL be summarised at most once per second.

#### Scenario: QML error
- **WHEN** QML code reports a warning
- **THEN** it appears in the log with its source location
