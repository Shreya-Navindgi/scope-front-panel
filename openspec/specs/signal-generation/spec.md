# signal-generation Specification

## Purpose

Provides repeatable simulated two-channel signals in place of acquisition hardware, with exact enough properties to verify triggering, decimation and measurement.

## Requirements

### Requirement: Two channels paced to real time
The system SHALL generate two channels at 1,000,000 samples per second each, in volts, paced against a monotonic clock so that delays do not accumulate.

#### Scenario: Sustained rate
- **WHEN** the generator runs for a measured period
- **THEN** the samples produced per channel match elapsed time × 1,000,000 to within the scheduling delay of the last block

#### Scenario: Late wake-up
- **WHEN** the generator wakes later than planned
- **THEN** it accounts for every overdue block, so the long-term rate is unchanged

### Requirement: Independent signal settings per channel
Each channel SHALL have its own signal type (sine, square or noisy sine), preset frequency and amplitude from 10 mV to 10 V, where amplitude means peak value.

#### Scenario: Clean sine or square
- **WHEN** a channel is set to sine or square with amplitude A
- **THEN** its samples reach exactly +A and −A in every period, within single-precision rounding

#### Scenario: Noisy sine
- **WHEN** a channel is set to noisy sine
- **THEN** its samples equal the clean sine plus zero-mean Gaussian noise with a standard deviation of 5% of the amplitude

#### Scenario: Amplitude out of range
- **WHEN** an amplitude outside 10 mV to 10 V is requested
- **THEN** the nearest limit is used

### Requirement: Preset frequencies without drift
The system SHALL offer exactly the 13 frequencies in 1-2-5 steps from 10 Hz to 100 kHz, each with a whole, even number of samples per period, and the waveform SHALL repeat exactly every period.

#### Scenario: Long run
- **WHEN** a clean signal has run for many periods
- **THEN** each period is sample-for-sample identical to the first

#### Scenario: Frequency changed while running
- **WHEN** the frequency of a channel changes
- **THEN** the new waveform starts at the beginning of its period on a block boundary

### Requirement: Glitch injection
When glitch injection is enabled, the system SHALL replace one sample on channel 1 with a spike of 3 × the channel's amplitude once every 1,000,000 samples. It SHALL be off by default.

#### Scenario: Glitch enabled
- **WHEN** 3,000,000 consecutive samples are generated with glitch injection on
- **THEN** channel 1 contains exactly 3 single-sample spikes, 1,000,000 samples apart, and channel 2 contains none

### Requirement: Identifiable generator thread
Generation SHALL run on its own thread, visible to the operating system as `SignalGen`.

#### Scenario: Thread listing
- **WHEN** the process's threads are listed while the generator runs
- **THEN** one of them is named `SignalGen`
