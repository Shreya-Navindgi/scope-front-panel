# monitor-target Specification

## Purpose

Finds or starts the process to be monitored, and makes sure that the numbers always belong to that process.

## Requirements

### Requirement: Choosing the target
The monitor SHALL accept exactly one of `--pid <pid>`, `--name <name>` and `-- <command>`. It SHALL refuse a process that does not exist or cannot be read, and a name that matches no process or several.

#### Scenario: Several matches
- **WHEN** `--name` matches two processes
- **THEN** the monitor lists their PIDs, asks for `--pid`, and does not start

### Requirement: Same process throughout
The monitor SHALL identify the target by PID and start time, and SHALL NOT report values of another process that later gets the same PID.

#### Scenario: PID reused
- **WHEN** the target has exited and its PID belongs to a new process
- **THEN** the run ends with the target recorded as exited

### Requirement: Stats source
When it launches the command, the monitor SHALL read stats lines from its stdout. When it attaches, it SHALL read them from the file given with `--stats-file`, if any. Lines that are not stats SHALL be ignored.

#### Scenario: Attached without a stats file
- **WHEN** the monitor attaches and no `--stats-file` is given
- **THEN** it samples normally and leaves the app columns blank

### Requirement: Clean stop
The run SHALL end after `--duration`, on Ctrl+C or SIGTERM, or when the target ends, and SHALL then complete all files and the report. The reason SHALL be recorded. A launched target's exit code or signal SHALL be recorded; for an attached one the log SHALL say that it is not available. The monitor SHALL stop a target that it launched, and SHALL leave an attached one running.

#### Scenario: Crash
- **WHEN** a launched target is killed by SIGSEGV
- **THEN** the run ends at once and the report shows the crash and its signal

#### Scenario: Ctrl+C
- **WHEN** the user presses Ctrl+C
- **THEN** a report of the samples so far is written, and stopping the launched target is not recorded as a crash
