#pragma once

#include "common/RecordView.h"
#include "common/Results.h"

namespace scope {

// Vpp, Vrms and frequency of a full-resolution record. The result is not valid
// if the record holds fewer than two periods. Runs in O(record length).
ChannelMeasurement measure(const RecordView &record);

} // namespace scope
