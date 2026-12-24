#pragma once

#include "common/Constants.h"
#include "common/RecordView.h"

#include <algorithm>
#include <atomic>
#include <vector>

namespace scope {

// Lock-free ring of samples for one channel, one producer thread and one
// consumer thread. The producer writes only free space and the consumer
// releases samples only when it has finished with them, so samples can be read
// in place.
//
// Indexes run freely through 2^32 and are compared by subtraction, which is
// correct because the capacity is a power of two.
class RingBuffer
{
public:
    // startIndex must be a multiple of kBlockSize. Tests use it to start near 2^32.
    explicit RingBuffer(std::uint32_t startIndex = 0)
        : m_data(kRingCapacity, 0.0f) // written now, so it does not look like growth later
        , m_head(startIndex)
        , m_tail(startIndex)
    {
    }
    RingBuffer(const RingBuffer &) = delete;
    RingBuffer &operator=(const RingBuffer &) = delete;

    // Producer thread.
    std::uint32_t freeSpace() const
    {
        return kRingCapacity
            - (m_head.load(std::memory_order_relaxed) - m_tail.load(std::memory_order_acquire));
    }
    std::uint32_t writeIndex() const { return m_head.load(std::memory_order_relaxed); }
    float *writePointer() { return &m_data[writeIndex() & kMask]; }
    void publishBlock()
    {
        m_head.store(writeIndex() + kBlockSize, std::memory_order_release);
    }

    // Consumer thread.
    std::uint32_t available() const { return m_head.load(std::memory_order_acquire) - readIndex(); }
    std::uint32_t readIndex() const { return m_tail.load(std::memory_order_relaxed); }
    void release(std::uint32_t count)
    {
        m_tail.store(readIndex() + count, std::memory_order_release);
    }
    // The samples [index, index + count), which must be available and unreleased.
    RecordView view(std::uint32_t index, std::uint32_t count) const
    {
        const std::uint32_t offset = index & kMask;
        const std::uint32_t firstSize = std::min(count, kRingCapacity - offset);
        return {&m_data[offset], firstSize, m_data.data(), count - firstSize};
    }

    const float *storage() const { return m_data.data(); }

private:
    static constexpr std::uint32_t kMask = kRingCapacity - 1;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);

    std::vector<float> m_data;
    alignas(64) std::atomic<std::uint32_t> m_head; // written by the producer
    alignas(64) std::atomic<std::uint32_t> m_tail; // written by the consumer
};

} // namespace scope
