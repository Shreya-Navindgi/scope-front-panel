#pragma once

#include "common/Settings.h"

#include <vector>

namespace scope {

// Generates both channels one block at a time. Has no thread or clock of its own.
class SignalGenerator
{
public:
    static constexpr float kNoiseFraction = 0.05f;  // noise deviation / amplitude
    static constexpr float kGlitchFactor = 3.0f;    // spike / amplitude
    static constexpr std::uint32_t kGlitchPeriod = kSampleRate;
    static constexpr std::uint32_t kGlitchOffset = kGlitchPeriod / 2;
    static constexpr std::uint32_t kTableSize = 4096;
    static constexpr std::uint32_t kNoiseSize = 65536;
    static constexpr std::size_t kTableBytes = (kTableSize + 1 + kNoiseSize) * sizeof(float);

    SignalGenerator();

    // Takes effect at the next block. Out-of-range values are limited. A channel
    // whose frequency changes starts again at the beginning of its period.
    void apply(const GeneratorSettings &settings);

    // Each pointer receives kBlockSize samples.
    void generateBlock(const std::array<float *, kChannels> &out);

    // Lets one block of signal time pass without producing samples.
    void skipBlock();

private:
    void generateSine(std::size_t channel, float *out) const;
    void generateSquare(std::size_t channel, float *out) const;
    void addNoise(std::size_t channel, float *out);

    GeneratorSettings m_settings;
    std::vector<float> m_cosine; // kTableSize + 1 entries, one period from the peak
    std::vector<float> m_noise;  // zero mean, unit deviation
    std::array<std::uint32_t, kChannels> m_phase{}; // samples into the current period
    std::uint32_t m_glitchPhase = 0;                // samples into the current second
    std::uint32_t m_random = 0x9E3779B9u;
};

} // namespace scope
