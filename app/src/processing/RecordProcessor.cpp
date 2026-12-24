#include "processing/RecordProcessor.h"

#include "processing/Decimator.h"
#include "processing/Measurements.h"

namespace scope {

void RecordProcessor::onRecord(const Record &record)
{
    const auto start = StageTimer::Clock::now();
    ++m_sequence;

    DisplayFrame &frame = frames.slot();
    for (std::size_t c = 0; c < kChannels; ++c)
        frame.pointCount = decimate(record.channels[c], frame.points[c].data());
    frame.sequence = m_sequence;
    frame.recordLength = record.length;
    frame.timebaseIndex = record.timebaseIndex;
    frame.columnPairs = usesColumnPairs(record.length);
    frame.triggered = record.triggered;
    m_lastInput.store(record.length, std::memory_order_relaxed);
    m_lastOutput.store(frame.pointCount, std::memory_order_relaxed);
    frames.publish();
    const auto decimated = StageTimer::Clock::now();
    decimationTime.add(decimated - start);
    m_busyTime += decimated - start;

    const std::uint64_t end = record.start + record.length;
    if (end < m_nextMeasurement)
        return;
    m_nextMeasurement = end + kMeasurementInterval;

    MeasurementSet &set = measurements.slot();
    for (std::size_t c = 0; c < kChannels; ++c)
        set.channels[c] = measure(record.channels[c]);
    set.sequence = m_sequence;
    measurements.publish();
    const auto measured = StageTimer::Clock::now();
    measurementTime.add(measured - decimated);
    m_busyTime += measured - decimated;
}

} // namespace scope
