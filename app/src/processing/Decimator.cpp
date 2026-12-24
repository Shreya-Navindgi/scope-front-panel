#include "processing/Decimator.h"

#include <algorithm>

namespace scope {

std::uint32_t decimate(const RecordView &record, float *out)
{
    const std::size_t length = record.size();
    if (!usesColumnPairs(length)) {
        out = std::copy_n(record.first, record.firstSize, out);
        std::copy_n(record.second, record.secondSize, out);
        return std::uint32_t(length);
    }

    std::size_t i = 0;
    for (std::uint64_t column = 0; column < kColumns; ++column) {
        const std::size_t end = std::size_t((column + 1) * length / kColumns);
        float minimum = record[i];
        float maximum = minimum;
        std::size_t minimumAt = i;
        std::size_t maximumAt = i;
        // A column can cross from the first part of the record to the second.
        while (i < end) {
            const bool inFirst = i < record.firstSize;
            const float *part = inFirst ? record.first : record.second;
            const std::size_t base = inFirst ? 0 : record.firstSize;
            const std::size_t stop = inFirst ? std::min(end, record.firstSize) : end;
            for (; i < stop; ++i) {
                const float v = part[i - base];
                if (v < minimum) {
                    minimum = v;
                    minimumAt = i;
                }
                if (v > maximum) {
                    maximum = v;
                    maximumAt = i;
                }
            }
        }
        const bool minimumFirst = minimumAt <= maximumAt;
        *out++ = minimumFirst ? minimum : maximum;
        *out++ = minimumFirst ? maximum : minimum;
    }
    return kMaxPoints;
}

} // namespace scope
