#include "processing/RecordProcessor.h"

#include "processing/Decimator.h"
#include "processing/Measurements.h"

namespace scope {

void RecordProcessor::onRecord(const Record &record)
{
    ++m_sequence;

    DisplayFrame &frame = frames.slot();
    for (std::size_t c = 0; c < kChannels; ++c)
        frame.pointCount = decimate(record.channels[c], frame.points[c].data());
    frame.sequence = m_sequence;
    frame.recordLength = record.length;
    frame.timebaseIndex = record.timebaseIndex;
    frame.columnPairs = usesColumnPairs(record.length);
    frame.triggered = record.triggered;
    frames.publish();

    const std::uint64_t end = record.start + record.length;
    if (end < m_nextMeasurement)
        return;
    m_nextMeasurement = end + kMeasurementInterval;

    MeasurementSet &set = measurements.slot();
    for (std::size_t c = 0; c < kChannels; ++c)
        set.channels[c] = measure(record.channels[c]);
    set.sequence = m_sequence;
    measurements.publish();
}

} // namespace scope
