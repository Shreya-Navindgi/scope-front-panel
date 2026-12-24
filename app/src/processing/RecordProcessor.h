#pragma once

#include "acquisition/Acquisition.h"
#include "common/LatestValue.h"
#include "common/Results.h"
#include "common/StageTimer.h"

#include <utility>

namespace scope {

// Turns each record into a display frame and, at most 5 times per second of
// signal, a set of measurements. Runs on the acquisition thread; other threads
// collect the results through the LatestValue objects.
class RecordProcessor : public RecordSink
{
public:
    void onRecord(const Record &record) override;

    LatestValue<DisplayFrame> frames;
    LatestValue<MeasurementSet> measurements;

    // Samples per channel in the latest record, and points drawn from it.
    struct Sizes {
        std::uint32_t input = 0;
        std::uint32_t output = 0;
    };
    Sizes lastSizes() const { return {m_lastInput.load(std::memory_order_relaxed),
                                      m_lastOutput.load(std::memory_order_relaxed)}; }

    StageTimer decimationTime;
    StageTimer measurementTime;

    // Acquisition thread: time spent in onRecord() since the last call.
    StageTimer::Clock::duration takeBusyTime() { return std::exchange(m_busyTime, {}); }

private:
    std::atomic<std::uint32_t> m_lastInput{0};
    std::atomic<std::uint32_t> m_lastOutput{0};
    StageTimer::Clock::duration m_busyTime{};
    std::uint64_t m_sequence = 0;
    std::uint64_t m_nextMeasurement = 0; // position of the earliest next one
};

} // namespace scope
