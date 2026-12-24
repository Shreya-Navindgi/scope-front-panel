#pragma once

#include "common/Results.h"

namespace scope {

// Laid out like the scene graph's 2D vertices.
struct PlotPoint {
    float x;
    float y;
};

constexpr float kPixelsPerDivisionX = float(kColumns) / kDivisions;
constexpr float kPixelsPerDivisionY = float(kPlotHeight) / kVerticalDivisions;

// The height at which a voltage is drawn. Lines are 1 px wide, so they are
// drawn through pixel centres to stay sharp.
inline float voltsToY(float volts, float voltsPerDiv)
{
    return kPlotHeight / 2.0f + 0.5f - volts / voltsPerDiv * kPixelsPerDivisionY;
}

// Fills kMaxPoints points for one channel. The trigger is at the centre of the
// plot. If the frame was captured at another timebase, it is stretched around
// the centre so that it still matches the time/div on the screen.
void fillTrace(const DisplayFrame &frame, std::size_t channel, float voltsPerDiv,
               std::uint8_t timebaseIndex, PlotPoint *out);

} // namespace scope
