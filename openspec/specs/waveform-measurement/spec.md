# waveform-measurement Specification

## Purpose

Reports Vpp, Vrms and frequency for each channel accurately enough to trust, and says so clearly when a record cannot support a reading.

## Requirements

### Requirement: Accurate on clean signals
For clean sine and square signals at the preset frequencies, Vpp, Vrms and frequency SHALL be within ±1% of the exact values whenever the record holds at least two full periods.

#### Scenario: Sine
- **WHEN** a clean sine of amplitude A and frequency f is measured
- **THEN** Vpp, Vrms and frequency are within ±1% of 2A, A/√2 and f

#### Scenario: Square
- **WHEN** a clean square of amplitude A and frequency f is measured
- **THEN** Vpp, Vrms and frequency are within ±1% of 2A, A and f

#### Scenario: Exactly two periods
- **WHEN** a record holds exactly two periods, starting at any point in the period
- **THEN** the readings are valid and within ±1%

### Requirement: No reading without two periods
When a record holds fewer than two full periods, all three values for that channel SHALL be marked not valid, for display as `---`.

#### Scenario: Too few periods
- **WHEN** a record holds fewer than two periods of the signal
- **THEN** Vpp, Vrms and frequency are all marked not valid

#### Scenario: Constant signal
- **WHEN** every sample in the record is the same
- **THEN** all three values are marked not valid

### Requirement: Full-resolution input
Measurements SHALL use the full record and not the decimated points.

#### Scenario: Slow timebase
- **WHEN** a 100 kHz sine is measured in a 1,000,000-sample record
- **THEN** the frequency is still within ±1%

### Requirement: Limited update rate
Measurements SHALL be produced at most 5 times per second of signal.

#### Scenario: Fast acquisitions
- **WHEN** records are captured faster than 5 per second
- **THEN** consecutive measurements are at least 200,000 samples apart
