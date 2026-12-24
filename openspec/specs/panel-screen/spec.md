# panel-screen Specification

## Purpose

Gives the user an instrument-like screen for an 800 × 480 touch display: controls, readouts and frame rate.

## Requirements

### Requirement: Fixed window
The application SHALL use one window of exactly 800 × 480 pixels that cannot be resized: an 800 × 400 plot above an 80-pixel control strip.

#### Scenario: Opening
- **WHEN** the application starts on a desktop
- **THEN** its window is 800 × 480

### Requirement: Touch controls
Every setting in `panel-settings` SHALL be reachable by touch or mouse from the control strip. Timebase, volts/div, trigger level and Run/Stop SHALL need no popup. Popups SHALL open inside the window. Buttons SHALL be at least 40 pixels in each direction.

#### Scenario: Less-used setting
- **WHEN** the user taps a channel's label in the strip
- **THEN** a popup offers on/off, signal type, frequency and amplitude for that channel

#### Scenario: Closing a popup
- **WHEN** the user taps the plot outside an open popup
- **THEN** the popup closes and no setting changes

### Requirement: Measurement readouts
The screen SHALL show Vpp, Vrms and frequency for each enabled channel, updated at most 5 times per second. A channel without a valid measurement SHALL show `---`.

#### Scenario: Too few periods
- **WHEN** a 1 kHz signal is shown at 10 µs/div
- **THEN** all three readouts show `---`

#### Scenario: Stopped
- **WHEN** the panel is stopped
- **THEN** the last readouts stay on screen

### Requirement: Frame-rate readout
While running, the screen SHALL show the frames actually displayed per second, averaged over about one second. While stopped it SHALL show no number.

#### Scenario: Running
- **WHEN** the panel has been running for two seconds
- **THEN** a frame rate based on displayed frames is shown
