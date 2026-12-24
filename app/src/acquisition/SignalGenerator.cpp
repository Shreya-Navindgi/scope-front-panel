#include "acquisition/SignalGenerator.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace scope {

SignalGenerator::SignalGenerator()
    : m_cosine(kTableSize + 1)
    , m_noise(kNoiseSize)
{
    constexpr double kTwoPi = 6.283185307179586;
    for (std::uint32_t i = 0; i <= kTableSize; ++i)
        m_cosine[i] = float(std::cos(kTwoPi * i / kTableSize));

    std::mt19937 engine(42);
    std::normal_distribution<double> gaussian;
    std::vector<double> values(kNoiseSize);
    double sum = 0.0;
    for (double &v : values)
        sum += v = gaussian(engine);
    const double mean = sum / kNoiseSize;
    double squares = 0.0;
    for (double v : values)
        squares += (v - mean) * (v - mean);
    const double deviation = std::sqrt(squares / kNoiseSize);
    for (std::uint32_t i = 0; i < kNoiseSize; ++i)
        m_noise[i] = float((values[i] - mean) / deviation);

    apply(GeneratorSettings{});
}

void SignalGenerator::apply(const GeneratorSettings &settings)
{
    const GeneratorSettings previous = m_settings;
    m_settings = settings;
    for (std::size_t c = 0; c < kChannels; ++c) {
        ChannelSignal &signal = m_settings.channels[c];
        signal.amplitude = std::clamp(signal.amplitude, kMinAmplitude, kMaxAmplitude);
        signal.frequencyIndex = std::min<std::uint8_t>(signal.frequencyIndex, kPresetCount - 1);
        if (signal.frequencyIndex != previous.channels[c].frequencyIndex)
            m_phase[c] = 0;
    }
}

void SignalGenerator::generateBlock(const std::array<float *, kChannels> &out)
{
    for (std::size_t c = 0; c < kChannels; ++c) {
        if (m_settings.channels[c].type == SignalType::Square)
            generateSquare(c, out[c]);
        else
            generateSine(c, out[c]);
        if (m_settings.channels[c].type == SignalType::NoisySine)
            addNoise(c, out[c]);
    }

    if (m_settings.glitch) {
        const std::uint32_t position =
            (kGlitchOffset + kGlitchPeriod - m_glitchPhase) % kGlitchPeriod;
        if (position < kBlockSize)
            out[0][position] = kGlitchFactor * m_settings.channels[0].amplitude;
    }
    skipBlock();
}

void SignalGenerator::skipBlock()
{
    for (std::size_t c = 0; c < kChannels; ++c)
        m_phase[c] = (m_phase[c] + kBlockSize) % periodSamples(m_settings.channels[c].frequencyIndex);
    m_glitchPhase = (m_glitchPhase + kBlockSize) % kGlitchPeriod;
}

void SignalGenerator::generateSine(std::size_t channel, float *out) const
{
    // The table position for sample n is n * kTableSize / period. It is kept as
    // a whole part and a remainder, which is exact and needs no division per
    // sample (Cortex-A8 has no divide instruction).
    const std::uint32_t period = periodSamples(m_settings.channels[channel].frequencyIndex);
    const float amplitude = m_settings.channels[channel].amplitude;
    const std::uint32_t wholeStep = kTableSize / period;
    const std::uint32_t remainderStep = kTableSize % period;
    const float perRemainder = 1.0f / float(period);

    std::uint32_t phase = m_phase[channel];
    std::uint32_t index = phase * kTableSize / period;
    std::uint32_t remainder = phase * kTableSize % period;
    for (std::uint32_t i = 0; i < kBlockSize; ++i) {
        const float a = m_cosine[index];
        const float b = m_cosine[index + 1];
        out[i] = amplitude * (a + (b - a) * (float(remainder) * perRemainder));

        index += wholeStep;
        remainder += remainderStep;
        if (remainder >= period) {
            remainder -= period;
            ++index;
        }
        if (++phase == period)
            phase = index = remainder = 0;
    }
}

void SignalGenerator::generateSquare(std::size_t channel, float *out) const
{
    const std::uint32_t period = periodSamples(m_settings.channels[channel].frequencyIndex);
    const float amplitude = m_settings.channels[channel].amplitude;
    std::uint32_t phase = m_phase[channel];
    for (std::uint32_t i = 0; i < kBlockSize; ++i) {
        out[i] = phase < period / 2 ? amplitude : -amplitude;
        if (++phase == period)
            phase = 0;
    }
}

void SignalGenerator::addNoise(std::size_t channel, float *out)
{
    // xorshift32: picks where in the table this block starts.
    m_random ^= m_random << 13;
    m_random ^= m_random >> 17;
    m_random ^= m_random << 5;
    const std::uint32_t start = m_random >> 16;
    const float deviation = kNoiseFraction * m_settings.channels[channel].amplitude;
    for (std::uint32_t i = 0; i < kBlockSize; ++i)
        out[i] += deviation * m_noise[(start + i) % kNoiseSize];
}

} // namespace scope
