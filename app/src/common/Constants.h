#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// Sizes and limits from docs/ARCHITECTURE.md.
namespace scope {

constexpr std::size_t kChannels = 2;
constexpr std::uint32_t kSampleRate = 1'000'000; // per channel, per second
constexpr std::uint32_t kBlockSize = 4096;       // samples
constexpr std::uint32_t kRingCapacity = 1u << 21; // samples per channel
constexpr std::uint32_t kRetention = 1'000'000;  // history kept for pre-trigger data

constexpr std::uint32_t kDivisions = 10;         // horizontal divisions per record
constexpr std::uint32_t kVerticalDivisions = 8;
constexpr std::uint32_t kMaxRecord = 1'000'000;  // samples at 100 ms/div
constexpr std::uint32_t kColumns = 800;          // plot width in pixels
constexpr std::uint32_t kMaxPoints = 2 * kColumns;
constexpr std::uint32_t kPlotHeight = 400;       // pixels

constexpr std::uint32_t kMinHoldOff = 16'667;    // samples, one 60 Hz frame
constexpr std::uint32_t kAutoTimeout = 100'000;  // samples, 100 ms
constexpr std::uint32_t kMeasurementInterval = 200'000; // samples, 5 per second
constexpr float kHysteresisDivisions = 0.1f;

constexpr std::size_t kPresetCount = 13;

// 1-2-5 steps from 10 us/div to 100 ms/div.
constexpr std::array<std::uint32_t, kPresetCount> kTimebaseMicroseconds{
    10, 20, 50, 100, 200, 500, 1'000, 2'000, 5'000, 10'000, 20'000, 50'000, 100'000};

// 1-2-5 steps from 10 Hz to 100 kHz.
constexpr std::array<std::uint32_t, kPresetCount> kFrequencyHz{
    10, 20, 50, 100, 200, 500, 1'000, 2'000, 5'000, 10'000, 20'000, 50'000, 100'000};

// 1-2-5 steps from 10 mV/div to 5 V/div.
constexpr std::array<std::uint32_t, 9> kMillivoltsPerDiv{10, 20, 50, 100, 200, 500, 1'000, 2'000, 5'000};

// 1-2-5 steps from 10 mV to 10 V, peak.
constexpr std::array<std::uint32_t, 10> kAmplitudeMillivolts{
    10, 20, 50, 100, 200, 500, 1'000, 2'000, 5'000, 10'000};

// One microsecond is one sample at 1 MS/s.
constexpr std::uint32_t recordLength(std::size_t timebaseIndex)
{
    return kTimebaseMicroseconds[timebaseIndex] * kDivisions;
}

constexpr std::uint32_t periodSamples(std::size_t frequencyIndex)
{
    return kSampleRate / kFrequencyHz[frequencyIndex];
}

constexpr bool presetPeriodsAreEvenAndWhole()
{
    for (std::uint32_t hz : kFrequencyHz) {
        if (kSampleRate % hz != 0 || (kSampleRate / hz) % 2 != 0)
            return false;
    }
    return true;
}

static_assert(presetPeriodsAreEvenAndWhole());
static_assert(recordLength(0) == 100 && recordLength(kPresetCount - 1) == kMaxRecord);
static_assert(kRingCapacity % kBlockSize == 0, "a block must never straddle the wrap point");
static_assert((kRingCapacity & (kRingCapacity - 1)) == 0, "index masking needs a power of two");

} // namespace scope
