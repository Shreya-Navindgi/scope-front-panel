# stats-output Specification

## Purpose

Tells an outside program, once per second, whether the panel is healthy, without ever slowing the panel down.

## Requirements

### Requirement: One line per second
The application SHALL publish one line of JSON per second with these fields: `seq`, `fps`, `live`, `state`, `timebase_s_div`, `acq_per_s`, `dropped_blocks` and `renderer`. `seq` SHALL start at 1 and rise by one per line, including lines that could not be delivered.

#### Scenario: Normal running
- **WHEN** the panel runs at 1 ms/div
- **THEN** each line has `state` "running", `timebase_s_div` 0.001, and `fps` equal to the frames shown divided by the measured time

#### Scenario: Stopped
- **WHEN** the panel is stopped for a whole second
- **THEN** the line has `state` "stopped" and `fps` and `acq_per_s` of 0

### Requirement: Live seconds
`live` SHALL be true only if the panel was running at 2 ms/div or faster for the whole period the line covers.

#### Scenario: Short interruption
- **WHEN** the timebase goes to 5 ms/div and back within one period
- **THEN** `live` is false for that line and true for the next

#### Scenario: Before the first frame
- **WHEN** a period began before any frame was on screen
- **THEN** `live` is false

### Requirement: Destinations
`--stats` SHALL accept `stdout`, `file=<path>` and `off`, with `stdout` as the default. A file SHALL always hold exactly one complete line.

#### Scenario: Reading the file at any moment
- **WHEN** another program reads the stats file repeatedly
- **THEN** every read gives one complete line

### Requirement: Never blocking
Publishing SHALL never wait for the reader. A line that cannot be written at once SHALL be dropped, and dropping SHALL be logged as a warning.

#### Scenario: Reader stops reading
- **WHEN** stdout is a pipe that nobody empties
- **THEN** lines are dropped, the panel keeps its frame rate, and lines flow again once the pipe is read

#### Scenario: Reader goes away
- **WHEN** the reading end of the pipe is closed
- **THEN** the panel keeps running
