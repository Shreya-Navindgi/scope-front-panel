#pragma once

#include "common/Constants.h"
#include "common/RecordView.h"

namespace scope {

// True if a record of this length is reduced to two points per pixel column.
constexpr bool usesColumnPairs(std::size_t length) { return length > kMaxPoints; }

// Writes at most kMaxPoints values to out and returns how many. Longer records
// give the minimum and maximum of each of 800 columns, in the order they
// occurred; shorter ones are copied. Runs in O(record length).
std::uint32_t decimate(const RecordView &record, float *out);

} // namespace scope
