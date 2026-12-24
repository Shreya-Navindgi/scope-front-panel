# panel-settings Specification

## Purpose

Holds every instrument setting in one place, keeps each within its limits, and passes consistent changes to the signal path and display.

## Requirements

### Requirement: Stepped settings
These SHALL change in 1-2-5 steps and stop at their limits: timebase from 10 µs/div to 100 ms/div, volts/div from 10 mV to 5 V, signal frequency from 10 Hz to 100 kHz, and signal amplitude from 10 mV to 10 V.

#### Scenario: Stepping through the range
- **WHEN** the timebase is stepped up repeatedly from 10 µs/div
- **THEN** it takes the values 10, 20, 50, 100 µs and so on to 100 ms/div, 13 in all

#### Scenario: Step past a limit
- **WHEN** a setting at its limit is stepped further
- **THEN** it does not change and no change is reported

### Requirement: Trigger settings
Trigger source, edge and mode SHALL be selectable. The level SHALL move in steps of 0.1 division of the source channel and stay within the visible ±4 divisions.

#### Scenario: Level limit
- **WHEN** the level is at +4 divisions and is raised
- **THEN** it stays at +4 divisions

#### Scenario: Volts/div makes the level invisible
- **WHEN** the level is 3 V and the source channel changes from 1 V/div to 0.5 V/div
- **THEN** the level becomes 2 V, the edge of the screen

### Requirement: Channel and run settings
Each channel SHALL have an on/off setting and a signal type of sine, square or noisy sine. The panel SHALL have a Run/Stop setting.

#### Scenario: Invalid value
- **WHEN** a value outside the allowed set is requested for any setting
- **THEN** the request is ignored

### Requirement: Change reporting
Every real change SHALL be reported to the screen and SHALL raise a revision number. Setting the current value again SHALL do neither.

#### Scenario: Same value
- **WHEN** Run is requested while running
- **THEN** no change is reported and the revision stays the same

#### Scenario: Reaching the signal path
- **WHEN** a setting that affects the signal or the capture changes
- **THEN** the signal path receives one consistent set of values
