# waveform-decimation Specification

## Purpose

Reduces a record to what an 800-pixel-wide plot can show, while guaranteeing that a captured single-sample spike is never lost.

## Requirements

### Requirement: Extremes kept in every column
For records longer than 1,600 samples, the system SHALL divide the record into 800 columns, assign every sample to exactly one column, and output each column's minimum and maximum in the order they occurred.

#### Scenario: Spike preserved
- **WHEN** a record contains a single-sample spike at any position
- **THEN** the spike's exact value appears in the output, at every timebase

#### Scenario: Column boundaries
- **WHEN** a spike is the first or last sample of a column, or of the record
- **THEN** it appears in that column and in no other

#### Scenario: Uneven division
- **WHEN** the record length is not a multiple of 800
- **THEN** every sample still belongs to exactly one column

### Requirement: Short records are drawn sample by sample
For records of 1,600 samples or fewer, the system SHALL output every sample unchanged and in order.

#### Scenario: Fewer samples than columns
- **WHEN** a record has 100 samples
- **THEN** the output has exactly those 100 points

### Requirement: Bounded output in volts
The output SHALL never exceed 1,600 points per channel and SHALL be expressed in volts.

#### Scenario: Longest record
- **WHEN** a record has 1,000,000 samples
- **THEN** the output has exactly 1,600 points per channel
