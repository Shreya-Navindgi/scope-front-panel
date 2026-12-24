#pragma once

#include <cstddef>

namespace scope {

// A read-only run of samples inside a ring buffer. It has two parts because the
// run may cross the end of the storage; the second part is often empty.
struct RecordView {
    const float *first = nullptr;
    std::size_t firstSize = 0;
    const float *second = nullptr;
    std::size_t secondSize = 0;

    std::size_t size() const { return firstSize + secondSize; }
    float operator[](std::size_t i) const
    {
        return i < firstSize ? first[i] : second[i - firstSize];
    }
};

} // namespace scope
