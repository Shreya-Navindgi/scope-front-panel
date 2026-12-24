#pragma once

#include "acquisition/RingBuffer.h"

namespace scope {

// Both channels' ring buffers. A block is accepted for both channels or for
// neither, so sample n of one channel always belongs with sample n of the other.
class ChannelBuffers
{
public:
    explicit ChannelBuffers(std::uint32_t startIndex = 0)
        : m_rings{RingBuffer(startIndex), RingBuffer(startIndex)}
    {
    }

    using BlockPointers = std::array<float *, kChannels>;

    // --- Producer thread ---

    bool hasRoomForBlock() const
    {
        return m_rings[0].freeSpace() >= kBlockSize && m_rings[1].freeSpace() >= kBlockSize;
    }
    // Where to write the next block. Only valid if hasRoomForBlock().
    BlockPointers writePointers()
    {
        return {m_rings[0].writePointer(), m_rings[1].writePointer()};
    }
    void publishBlock()
    {
        if (m_breakPending) {
            // Stored before the block is published, so a consumer that sees the
            // block also sees the break.
            m_breakIndex.store(m_rings[0].writeIndex(), std::memory_order_relaxed);
            m_breakCount.fetch_add(1, std::memory_order_release);
            m_breakPending = false;
        }
        m_rings[0].publishBlock();
        m_rings[1].publishBlock();
    }
    void dropBlock()
    {
        m_breakPending = true;
        m_droppedBlocks.fetch_add(1, std::memory_order_relaxed);
    }

    // --- Consumer thread ---

    // Samples ready on both channels. One channel is published before the other,
    // so the smaller count is the safe one.
    std::uint32_t available() const
    {
        return std::min(m_rings[0].available(), m_rings[1].available());
    }
    std::uint32_t readIndex() const { return m_rings[0].readIndex(); }
    RecordView view(std::size_t channel, std::uint32_t index, std::uint32_t count) const
    {
        return m_rings[channel].view(index, count);
    }
    void release(std::uint32_t count)
    {
        for (RingBuffer &ring : m_rings)
            ring.release(count);
    }
    // Call after available(). True if blocks were dropped since the last call;
    // index is then the first sample after the newest break.
    bool takeBreak(std::uint32_t &index)
    {
        const std::uint32_t count = m_breakCount.load(std::memory_order_acquire);
        if (count == m_breaksSeen)
            return false;
        m_breaksSeen = count;
        index = m_breakIndex.load(std::memory_order_relaxed);
        return true;
    }

    // --- Any thread ---

    std::uint32_t droppedBlocks() const { return m_droppedBlocks.load(std::memory_order_relaxed); }
    const float *storage(std::size_t channel) const { return m_rings[channel].storage(); }

private:
    std::array<RingBuffer, kChannels> m_rings;
    std::atomic<std::uint32_t> m_breakIndex{0};
    std::atomic<std::uint32_t> m_breakCount{0};
    std::atomic<std::uint32_t> m_droppedBlocks{0};
    bool m_breakPending = false;    // producer only
    std::uint32_t m_breaksSeen = 0; // consumer only

    friend class RingBufferTest; // fills one channel only
};

} // namespace scope
