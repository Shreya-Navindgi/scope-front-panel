#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>

namespace scope {

// Durations of one kind of work. The thread doing the work adds them, and
// another collects a summary, with no lock.
class StageTimer
{
public:
    using Clock = std::chrono::steady_clock;

    struct Summary {
        std::uint32_t count = 0;
        double averageUs = 0.0;
        double maximumUs = 0.0;
    };

    void add(Clock::duration duration)
    {
        const auto ns =
            std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count());
        m_sum.fetch_add(ns, std::memory_order_relaxed);
        m_count.fetch_add(1, std::memory_order_relaxed);
        std::uint64_t maximum = m_maximum.load(std::memory_order_relaxed);
        while (ns > maximum
               && !m_maximum.compare_exchange_weak(maximum, ns, std::memory_order_relaxed)) {
        }
    }

    // Everything since the last call. A duration added at this very moment may
    // be split between two summaries.
    Summary take()
    {
        Summary summary;
        summary.count = m_count.exchange(0, std::memory_order_relaxed);
        const auto sum = double(m_sum.exchange(0, std::memory_order_relaxed));
        summary.averageUs = summary.count ? sum / summary.count / 1000.0 : 0.0;
        summary.maximumUs = double(m_maximum.exchange(0, std::memory_order_relaxed)) / 1000.0;
        return summary;
    }

private:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    std::atomic<std::uint64_t> m_sum{0}; // nanoseconds
    std::atomic<std::uint64_t> m_maximum{0};
    std::atomic<std::uint32_t> m_count{0};
};

} // namespace scope
