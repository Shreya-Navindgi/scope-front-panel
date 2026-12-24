# sample-buffering Specification

## Purpose

Moves samples from the generator to acquisition without either side waiting for the other, using memory that is fixed at start-up.

## Requirements

### Requirement: Fixed memory
Each channel SHALL have one buffer of 2,097,152 single-precision samples, allocated and written at start-up. No sample memory SHALL be allocated afterwards.

#### Scenario: Running signal path
- **WHEN** the signal path has started and is running
- **THEN** the size and location of both buffers stay the same

### Requirement: Samples arrive intact and in order
The consumer SHALL receive every accepted sample once, unchanged and in order, while producer and consumer run on different threads and across any wrap of the buffer or its counters.

#### Scenario: Buffer wraparound
- **WHEN** more samples than the buffer holds are written and consumed over time
- **THEN** the consumer reads them all in order with the correct values

#### Scenario: Counter wraparound
- **WHEN** the 32-bit position counters pass 2^32
- **THEN** fill level and sample order remain correct

#### Scenario: Concurrent access
- **WHEN** one thread writes while another reads
- **THEN** no data race occurs and all samples arrive in order

### Requirement: Empty and full are distinguished
The system SHALL report an empty buffer as having no samples and a full buffer as having no free space, and SHALL never overwrite unreleased samples.

#### Scenario: Empty buffer
- **WHEN** nothing has been written, or everything has been released
- **THEN** zero samples are available and the whole capacity is free

#### Scenario: Full buffer
- **WHEN** 2,097,152 samples are unreleased
- **THEN** a further block is refused and existing samples are unchanged

### Requirement: Dropped blocks keep channels aligned
If either channel lacks room for a 4,096-sample block, the block SHALL be dropped for both channels and counted once.

#### Scenario: One channel full
- **WHEN** only one channel lacks room for the next block
- **THEN** neither channel receives it and the dropped-block count rises by one

#### Scenario: Recovery after a drop
- **WHEN** space becomes available after dropped blocks
- **THEN** the consumer can identify where the break lies, and both channels resume at the same position
