#pragma once

#include "common/Constants.h"

#include <type_traits>

namespace scope {

enum class SignalType : std::uint8_t { Sine, Square, NoisySine };
enum class TriggerEdge : std::uint8_t { Rising, Falling };
enum class TriggerMode : std::uint8_t { Auto, Normal };

constexpr float kMinAmplitude = 0.01f; // volts, peak
constexpr float kMaxAmplitude = 10.0f;

struct ChannelSignal {
    SignalType type = SignalType::Sine;
    std::uint8_t frequencyIndex = 6; // into kFrequencyHz: 1 kHz
    float amplitude = 1.0f;          // volts, peak
};

struct GeneratorSettings {
    std::array<ChannelSignal, kChannels> channels{};
    bool glitch = false; // 3 x amplitude spike on channel 1, once per second
};

struct AcquisitionSettings {
    std::uint8_t timebaseIndex = 6; // into kTimebaseMicroseconds: 1 ms/div
    std::uint8_t triggerSource = 0;
    TriggerEdge edge = TriggerEdge::Rising;
    TriggerMode mode = TriggerMode::Auto;
    bool running = true;
    float triggerLevel = 0.0f; // volts
    std::array<float, kChannels> voltsPerDiv{1.0f, 1.0f};

    bool operator==(const AcquisitionSettings &other) const
    {
        return timebaseIndex == other.timebaseIndex && triggerSource == other.triggerSource
            && edge == other.edge && mode == other.mode && running == other.running
            && triggerLevel == other.triggerLevel && voltsPerDiv == other.voltsPerDiv;
    }
    bool operator!=(const AcquisitionSettings &other) const { return !(*this == other); }
};

// Limits from the memory budget in docs/ARCHITECTURE.md.
static_assert(sizeof(GeneratorSettings) <= 128 && std::is_trivially_copyable_v<GeneratorSettings>);
static_assert(sizeof(AcquisitionSettings) <= 128 && std::is_trivially_copyable_v<AcquisitionSettings>);

} // namespace scope
