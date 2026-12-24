# app-startup Specification

## Purpose

Defines how the front panel is started and what it reports, so that a recorded run can be tied to its rendering setup.

## Requirements

### Requirement: Glitch flag
With `--glitch`, channel 1 SHALL contain a single-sample spike of 3 × its amplitude once per second. Without the flag there SHALL be none.

#### Scenario: Flag given
- **WHEN** the application starts with `--glitch`
- **THEN** a spike appears on channel 1 once per second

#### Scenario: Unknown flag
- **WHEN** an unknown flag is given
- **THEN** the application prints an error and exits with a non-zero code

### Requirement: Start-up report
At start-up the application SHALL log its flags, the Qt version, the GPU renderer, platform plugin, scene-graph backend, graphics API, screen size, and whether rendering runs on its own thread.

#### Scenario: Software rendering
- **WHEN** the system falls back to software rendering
- **THEN** the logged renderer shows it

### Requirement: Separate render thread
The application SHALL ask for rendering on its own thread unless the user has chosen another render loop.

#### Scenario: Default start
- **WHEN** no render loop is chosen by the user
- **THEN** the log reports rendering on a separate thread, or that this was not granted

### Requirement: Flag values
The application SHALL refuse invalid flag values with an error message and a non-zero exit code.

#### Scenario: Invalid value
- **WHEN** a seed, leak rate or stats destination is not valid
- **THEN** the application names the problem and does not start

#### Scenario: Optional leak rate
- **WHEN** `--inject-leak` is followed by another flag or by nothing
- **THEN** the default rate is used
