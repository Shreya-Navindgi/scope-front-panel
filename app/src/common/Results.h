#pragma once

#include "common/Constants.h"

#include <type_traits>

namespace scope {

// What the display needs to draw one record. Values are volts.
struct DisplayFrame {
    std::array<std::array<float, kMaxPoints>, kChannels> points{};
    std::uint64_t sequence = 0;     // counts published records
    std::uint32_t pointCount = 0;   // valid points per channel
    std::uint32_t recordLength = 0; // samples per channel before decimation
    std::uint8_t timebaseIndex = 0;
    bool columnPairs = false; // true: two points per pixel column; false: one per sample
    bool triggered = false;   // false for free-run records
};

struct ChannelMeasurement {
    float vpp = 0.0f;       // volts
    float vrms = 0.0f;      // volts
    float frequency = 0.0f; // hertz
    bool valid = false;     // false: show "---"
};

struct MeasurementSet {
    std::array<ChannelMeasurement, kChannels> channels{};
    std::uint64_t sequence = 0; // sequence of the record that was measured
};

// Limits from the memory budget in docs/ARCHITECTURE.md.
static_assert(sizeof(DisplayFrame) <= 2 * kMaxPoints * sizeof(float) + 64);
static_assert(sizeof(MeasurementSet) <= 64);
static_assert(std::is_trivially_copyable_v<DisplayFrame> && std::is_trivially_copyable_v<MeasurementSet>);

} // namespace scope
