# leak-injection Specification

## Purpose

Creates a memory leak of known size, to prove that the monitor detects one.

## Requirements

### Requirement: Known leak rate
With `--inject-leak <KB-per-minute>`, the application SHALL allocate that much memory per minute, write to every page of it, and never free it. The rate SHALL be 50 when the flag has no value. Without the flag nothing SHALL be leaked.

#### Scenario: Default rate
- **WHEN** `--inject-leak` is given without a value
- **THEN** 50 KB per minute are leaked

#### Scenario: Growth is visible outside
- **WHEN** 1 MB has been leaked
- **THEN** the memory that only this process uses has grown by 1 MB

#### Scenario: Late timer
- **WHEN** the application was busy and a leak step came late
- **THEN** the next step makes up for it, so the rate holds

### Requirement: Leaked total is logged
The total leaked so far SHALL be logged at regular intervals.

#### Scenario: Checking the monitor
- **WHEN** a leak run has ended
- **THEN** the log shows how much was leaked and when
