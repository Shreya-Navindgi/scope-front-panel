# Spec Delta

## MODIFIED Requirements

### Requirement: Start-up report
At start-up the application SHALL log its flags, the Qt version, the GPU renderer, platform plugin, scene-graph backend, graphics API, screen size, and whether rendering runs on its own thread.

#### Scenario: Software rendering
- **WHEN** the system falls back to software rendering
- **THEN** the logged renderer shows it

## ADDED Requirements

### Requirement: Flag values
The application SHALL refuse invalid flag values with an error message and a non-zero exit code.

#### Scenario: Invalid value
- **WHEN** a seed, leak rate or stats destination is not valid
- **THEN** the application names the problem and does not start

#### Scenario: Optional leak rate
- **WHEN** `--inject-leak` is followed by another flag or by nothing
- **THEN** the default rate is used
