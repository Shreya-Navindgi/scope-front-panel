# triggered-acquisition Specification

## Purpose

Turns the continuous sample stream into stable, trigger-aligned records, and defines what is captured in each mode and state.

## Requirements

### Requirement: Record length follows the timebase
A record SHALL span 10 divisions, giving 100 samples per channel at 10 µs/div and 1,000,000 at 100 ms/div, for the 13 timebases in 1-2-5 steps between them.

#### Scenario: Fastest and slowest timebase
- **WHEN** the timebase is 10 µs/div or 100 ms/div
- **THEN** each record holds 100 or 1,000,000 samples per channel respectively

### Requirement: Edge trigger at the set level
The trigger SHALL fire on the chosen source channel at the first sample that reaches the level in the chosen direction, after the signal has been beyond the level on the opposite side by more than 0.1 division. The trigger sample SHALL be at the centre of the record.

#### Scenario: Rising edge
- **WHEN** a rising trigger is set and the signal climbs through the level
- **THEN** the trigger sample is the first at or above the level

#### Scenario: Falling edge
- **WHEN** a falling trigger is set and the signal drops through the level
- **THEN** the trigger sample is the first at or below the level

#### Scenario: Noise at the level
- **WHEN** the signal moves around the level by less than 0.1 division
- **THEN** no further trigger fires

#### Scenario: Single-sample spike
- **WHEN** the level lies between the signal's peak and a spike of one sample
- **THEN** the trigger fires on the spike

### Requirement: Normal mode
In Normal mode the system SHALL produce records only when the trigger fires.

#### Scenario: No trigger
- **WHEN** the level is never crossed in Normal mode
- **THEN** no record is produced, however long the signal runs

### Requirement: Auto mode
In Auto mode the system SHALL free-run when 100,000 samples (100 ms) are searched without a trigger, and SHALL return to triggered records when an edge is found.

#### Scenario: No trigger arrives
- **WHEN** 100,000 samples pass without an edge in Auto mode
- **THEN** records of the latest samples are produced until an edge is found

#### Scenario: Edge at the limit
- **WHEN** an edge arrives on the 100,000th searched sample
- **THEN** it triggers normally and free-run does not start

#### Scenario: Edge during free-run
- **WHEN** an edge is found while free-running
- **THEN** the next record is centred on that edge

### Requirement: Hold-off
After a trigger, the system SHALL ignore edges for one record length or 16,667 samples, whichever is longer, and records SHALL never overlap.

#### Scenario: Fast repetitive signal
- **WHEN** a 100 kHz signal is viewed at 10 µs/div
- **THEN** consecutive triggers are at least 16,667 samples apart

#### Scenario: Slow timebase
- **WHEN** records are longer than 16,667 samples
- **THEN** no sample appears in two records

### Requirement: Run and Stop
Stop SHALL end acquisition and leave the last complete record's results available. Run SHALL arm the trigger again.

#### Scenario: Stop during a record
- **WHEN** acquisition is stopped before a record is complete
- **THEN** the partial record is discarded and the previous results stay available

#### Scenario: Run after Stop
- **WHEN** acquisition is started again
- **THEN** the state is Armed and new records are produced under the mode's rules

### Requirement: Settings changes restart the search
A change of timebase, volts/div or any trigger setting SHALL discard a partial record and restart the search with the new settings.

#### Scenario: Timebase changed mid-record
- **WHEN** the timebase changes while a record is being collected
- **THEN** the next record produced has the new length throughout

### Requirement: Records contain no breaks
A record SHALL contain only consecutive samples.

#### Scenario: Blocks dropped
- **WHEN** a block is dropped while a record is being collected
- **THEN** that record is discarded and no record includes samples from both sides of the break

### Requirement: Observable acquisition state
The system SHALL expose its current state (Stopped, Armed, Triggered or Auto) and the number of acquisitions. Acquisition SHALL run on a thread visible to the operating system as `Acquisition`, at lower priority than the generator.

#### Scenario: Thread listing
- **WHEN** the process's threads are listed while acquisition runs
- **THEN** one is named `Acquisition` and has a nice value of 5

#### Scenario: Shutdown
- **WHEN** the signal path is told to shut down in any state
- **THEN** both threads finish without deadlock
