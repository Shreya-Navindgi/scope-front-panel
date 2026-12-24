#include "view/WaveformGeometry.h"

#include <algorithm>

namespace scope {

void fillTrace(const DisplayFrame &frame, std::size_t channel, float voltsPerDiv,
               std::uint8_t timebaseIndex, PlotPoint *out)
{
    constexpr float kCentre = kColumns / 2.0f;
    const float zoom = float(kTimebaseMicroseconds[frame.timebaseIndex])
        / float(kTimebaseMicroseconds[timebaseIndex]);
    const std::uint32_t count = std::min(frame.pointCount, kMaxPoints);
    // Both points of a decimated column share one x.
    const std::uint32_t pointsPerX = frame.columnPairs ? 2 : 1;
    const float spacing = count > 0 ? float(kColumns * pointsPerX) / float(count) : 0.0f;

    PlotPoint point{kCentre, voltsToY(0.0f, voltsPerDiv)};
    for (std::uint32_t i = 0; i < count; ++i) {
        point.x = kCentre + 0.5f + (float(i / pointsPerX) * spacing - kCentre) * zoom;
        point.y = voltsToY(frame.points[channel][i], voltsPerDiv);
        out[i] = point;
    }
    // Always the same number of points: Qt reallocates when the count changes.
    std::fill(out + count, out + kMaxPoints, point);
}

} // namespace scope
