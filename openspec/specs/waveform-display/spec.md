# waveform-display Specification

## Purpose

Shows captured records on the plot at the correct scale and keeps the display redrawing at a steady rate without memory growth.

## Requirements

### Requirement: Waveform traces
The plot SHALL be 800 × 400 pixels and show each enabled channel as a 1-pixel line in its own colour. Zero volts SHALL be at the vertical centre, and one division SHALL be 50 pixels high and 80 pixels wide. Anything outside the plot SHALL be cut off.

#### Scenario: Known amplitude
- **WHEN** a channel at 1 V/div shows a value of +1 V
- **THEN** it is drawn 50 pixels above the centre

#### Scenario: Channel switched off
- **WHEN** a channel is switched off
- **THEN** its trace disappears and the other channel is unaffected

#### Scenario: Spike in a long record
- **WHEN** a 100 ms/div record contains a single-sample spike
- **THEN** the spike is drawn at its full height in its pixel column

### Requirement: Constant drawing size
Each channel SHALL use the same number of points in every frame, 1,600, whatever the record length.

#### Scenario: Short record
- **WHEN** a record has 100 samples
- **THEN** all 100 are drawn across the full width, and the remaining points repeat the last one

### Requirement: Scale matches the settings
The trace SHALL always match the volts/div and time/div shown on the panel, including while stopped or while the first record at a new timebase is still being captured.

#### Scenario: Volts/div changed while stopped
- **WHEN** volts/div changes from 1 V to 2 V in Stop
- **THEN** the frozen trace is redrawn at half the height

#### Scenario: Timebase changed while stopped
- **WHEN** the timebase changes from 1 ms/div to 2 ms/div in Stop
- **THEN** the frozen trace is drawn at half the width around the trigger point

### Requirement: Graticule
The plot SHALL show 10 horizontal and 8 vertical divisions, with the centre lines standing out.

#### Scenario: Start-up
- **WHEN** the application opens
- **THEN** the graticule is visible, even before the first record

### Requirement: Trigger marker
The plot SHALL mark the trigger level at the source channel's scale, in the source channel's colour.

#### Scenario: Level changed
- **WHEN** the level is raised by one division
- **THEN** the marker moves up 50 pixels

### Requirement: Continuous redraw while running
While running, the display SHALL draw a new frame at every screen refresh at every timebase, even if no new record has arrived. While stopped it SHALL draw only when something changes.

#### Scenario: Slowest timebase
- **WHEN** the panel runs at 100 ms/div, where records arrive once per second
- **THEN** the frame rate stays close to the rate at 1 ms/div

#### Scenario: Stopped
- **WHEN** the panel is stopped and nobody touches it
- **THEN** no frames are drawn
