#pragma once

#include <atomic>
#include <cstdint>

namespace scope {

// Counts frames that reached the screen. The render thread adds; any thread reads.
class FrameCounter
{
public:
    void add() { m_frames.fetch_add(1, std::memory_order_relaxed); }
    std::uint32_t total() const { return m_frames.load(std::memory_order_relaxed); }

private:
    std::atomic<std::uint32_t> m_frames{0};
};

} // namespace scope
