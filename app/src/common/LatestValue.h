#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace scope {

// Hands the newest value from one writer thread to one reader thread. Neither
// ever waits. The writer and the reader own one slot each; the third is swapped
// between them. Values the reader did not collect in time are skipped.
template <typename T>
class LatestValue
{
public:
    LatestValue() = default;
    explicit LatestValue(const T &initial) { m_slots.fill(initial); }
    LatestValue(const LatestValue &) = delete;
    LatestValue &operator=(const LatestValue &) = delete;

    // Writer thread: fill slot(), then publish(). The slot holds old data.
    T &slot() { return m_slots[m_back]; }
    void publish()
    {
        // Release our writes; acquire so the slot we get back is safe to reuse.
        m_back = m_middle.exchange(std::uint8_t(m_back | kFresh), std::memory_order_acq_rel) & kIndex;
    }
    void write(const T &value)
    {
        slot() = value;
        publish();
    }

    // Any thread: whether a value is waiting for the reader.
    bool hasNew() const { return m_middle.load(std::memory_order_relaxed) & kFresh; }

    // Reader thread: true if a newer value is now in value().
    bool update()
    {
        if (!hasNew())
            return false;
        m_front = m_middle.exchange(m_front, std::memory_order_acq_rel) & kIndex;
        return true;
    }
    const T &value() const { return m_slots[m_front]; }

private:
    static constexpr std::uint8_t kIndex = 3;
    static constexpr std::uint8_t kFresh = 4;
    static_assert(std::atomic<std::uint8_t>::is_always_lock_free);

    std::array<T, 3> m_slots{};
    alignas(64) std::uint8_t m_back = 0;
    alignas(64) std::atomic<std::uint8_t> m_middle{1};
    alignas(64) std::uint8_t m_front = 2;
};

} // namespace scope
