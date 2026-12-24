#pragma once

#include "acquisition/Acquisition.h"
#include "common/LatestValue.h"
#include "common/Results.h"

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

private:
    std::uint64_t m_sequence = 0;
    std::uint64_t m_nextMeasurement = 0; // position of the earliest next one
};

} // namespace scope
