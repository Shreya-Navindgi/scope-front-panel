#pragma once

#include "common/StageTimer.h"

#include <optional>

namespace scope {

// Counts and times the frames that reached the screen. The render thread adds;
// other threads read.
class FrameCounter
{
public:
    // --- Render thread ---

    void beginDrawing() { m_drawingStart = StageTimer::Clock::now(); }
    void endDrawing() { m_drawing.add(StageTimer::Clock::now() - m_drawingStart); }
    void add() // a frame is on the screen
    {
        m_frames.fetch_add(1, std::memory_order_relaxed);
        const auto now = StageTimer::Clock::now();
        const bool running = m_running.load(std::memory_order_relaxed);
        if (running && m_lastFrame)
            m_interval.add(now - *m_lastFrame);
        // While stopped, the time between frames says nothing about the display.
        m_lastFrame = running ? std::optional(now) : std::nullopt;
    }

    // --- Any thread ---

    std::uint32_t total() const { return m_frames.load(std::memory_order_relaxed); }
    void setRunning(bool running) { m_running.store(running, std::memory_order_relaxed); }

    // --- One reader thread ---

    StageTimer &interval() { return m_interval; } // between two frames
    StageTimer &drawing() { return m_drawing; }   // sync and rendering, without vsync

private:
    std::atomic<std::uint32_t> m_frames{0};
    std::atomic<bool> m_running{true};
    StageTimer m_interval;
    StageTimer m_drawing;
    StageTimer::Clock::time_point m_drawingStart{};           // render thread only
    std::optional<StageTimer::Clock::time_point> m_lastFrame; // render thread only
};

} // namespace scope
