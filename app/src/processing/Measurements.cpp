#include "processing/Measurements.h"

#include <algorithm>
#include <cmath>

namespace scope {
namespace {

// Adds many floats accurately without a double addition per sample, which is
// slow on Cortex-A8: short runs are summed as float, then added to a double.
class Accumulator
{
public:
    void add(float v)
    {
        m_partial += v;
        if (++m_count == kGroup) {
            m_total += double(m_partial);
            m_partial = 0.0f;
            m_count = 0;
        }
    }
    double sum() const { return m_total + double(m_partial); }

private:
    static constexpr int kGroup = 1024;
    double m_total = 0.0;
    float m_partial = 0.0f;
    int m_count = 0;
};

template <typename Function>
void forEachSample(const RecordView &record, Function function)
{
    for (std::size_t i = 0; i < record.firstSize; ++i)
        function(record.first[i]);
    for (std::size_t i = 0; i < record.secondSize; ++i)
        function(record.second[i]);
}

// Crossings of the mean in one direction.
struct Crossings {
    bool primed = false;
    std::uint32_t count = 0;
    double firstTime = 0.0; // in samples, interpolated
    double lastTime = 0.0;
    std::size_t firstIndex = 0;
    std::size_t lastIndex = 0;
    double firstSquares = 0.0; // sum of squares before the crossing sample
    double lastSquares = 0.0;

    void add(std::size_t index, float before, float after, double squares)
    {
        lastTime = double(index) - 1.0 + double(before) / (double(before) - double(after));
        lastIndex = index;
        lastSquares = squares;
        if (count++ == 0) {
            firstTime = lastTime;
            firstIndex = index;
            firstSquares = squares;
        }
        primed = false;
    }
};

} // namespace

ChannelMeasurement measure(const RecordView &record)
{
    const std::size_t length = record.size();
    if (length < 2)
        return {};

    float minimum = record[0];
    float maximum = minimum;
    Accumulator sum;
    Accumulator sumOfSquares;
    forEachSample(record, [&](float v) {
        minimum = std::min(minimum, v);
        maximum = std::max(maximum, v);
        sum.add(v);
        sumOfSquares.add(v * v);
    });
    if (minimum == maximum)
        return {};

    // The mean, unlike the midpoint of minimum and maximum, stays inside the
    // signal when a glitch is present.
    const double mean = sum.sum() / double(length);
    const double variance = std::max(0.0, sumOfSquares.sum() / double(length) - mean * mean);
    const float level = float(mean);
    const float hysteresis = float(0.2 * std::sqrt(variance));

    Crossings rising;
    Crossings falling;
    Accumulator squares;
    std::size_t index = 0;
    float before = 0.0f;
    forEachSample(record, [&](float sample) {
        const float v = sample - level;
        if (rising.primed && v >= 0.0f)
            rising.add(index, before, v, squares.sum());
        else if (v < -hysteresis)
            rising.primed = true;
        if (falling.primed && v <= 0.0f)
            falling.add(index, before, v, squares.sum());
        else if (v > hysteresis)
            falling.primed = true;
        squares.add(sample * sample);
        before = v;
        ++index;
    });

    // In a record of exactly two periods, one direction can have a single
    // usable crossing while the other has two.
    const Crossings &best = falling.count > rising.count ? falling : rising;
    if (best.count < 2)
        return {};
    const double period = (best.lastTime - best.firstTime) / double(best.count - 1);
    // Half a sample of tolerance, so rounding cannot reject exactly two periods.
    if (double(length) < 2.0 * period - 0.5)
        return {};

    ChannelMeasurement result;
    result.vpp = maximum - minimum;
    result.vrms = float(std::sqrt((best.lastSquares - best.firstSquares)
                                  / double(best.lastIndex - best.firstIndex)));
    result.frequency = float(double(kSampleRate) / period);
    result.valid = true;
    return result;
}

} // namespace scope
