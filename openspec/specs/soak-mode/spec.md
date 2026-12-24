# soak-mode Specification

## Purpose

Operates the panel by itself for long runs, in a way that can be repeated exactly.

## Requirements

### Requirement: Random changes
With `--soak`, the application SHALL change one setting every 2 to 5 seconds, choosing among timebase, volts/div, signal type, trigger settings and Run/Stop. Each SHALL be a real change within the setting's limits. Soak mode SHALL be off by default.

#### Scenario: Spacing
- **WHEN** soak mode runs
- **THEN** every interval between changes is planned at 2 to 5 seconds

#### Scenario: After a stop
- **WHEN** soak mode has stopped the panel
- **THEN** its next change is to run again

### Requirement: Repeatable sequence
The sequence of intervals and changes SHALL depend only on the seed, given with `--seed N` and 1 by default, as long as nobody else changes settings.

#### Scenario: Same seed
- **WHEN** two runs use the same seed
- **THEN** they make the same changes with the same planned intervals

#### Scenario: Different seed
- **WHEN** two runs use different seeds
- **THEN** their sequences differ

### Requirement: Changes are logged
Every soak change SHALL be logged with its number, planned interval and new value.

#### Scenario: Following a run
- **WHEN** a soak run has ended
- **THEN** the log lists every change in order
