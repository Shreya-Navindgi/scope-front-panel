#pragma once

#include "common/Settings.h"

namespace scope {

// Finds edges in a stream of samples. After an edge, the signal must move back
// beyond the level by more than the hysteresis before the next one counts.
class EdgeTrigger
{
public:
    void configure(float level, float hysteresis, TriggerEdge edge)
    {
        // A falling edge is a rising edge of the inverted signal.
        m_sign = edge == TriggerEdge::Rising ? 1.0f : -1.0f;
        m_level = m_sign * level;
        m_rearmLevel = m_level - hysteresis;
        reset();
    }
    void reset() { m_primed = false; }

    // True if this sample is the first to reach the level.
    bool feed(float sample)
    {
        const float v = m_sign * sample;
        if (m_primed && v >= m_level) {
            m_primed = false;
            return true;
        }
        if (v < m_rearmLevel)
            m_primed = true;
        return false;
    }

private:
    float m_sign = 1.0f;
    float m_level = 0.0f;
    float m_rearmLevel = 0.0f;
    bool m_primed = false;
};

} // namespace scope
