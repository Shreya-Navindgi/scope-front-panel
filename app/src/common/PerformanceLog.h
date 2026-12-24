#pragma once

#include "acquisition/SignalPath.h"
#include "view/FrameCounter.h"

#include <QObject>
#include <QTimer>

namespace scope {

// Logs one line of timings per second, memory every 10 seconds, and warnings
// when samples were dropped or generated late.
class PerformanceLog : public QObject
{
    Q_OBJECT

public:
    PerformanceLog(SignalPath &signalPath, FrameCounter &frames, QObject *parent = nullptr);

    void start();

private:
    void logSummary();
    void logMemory();

    SignalPath &m_signalPath;
    FrameCounter &m_frames;
    QTimer m_summaryTimer;
    QTimer m_memoryTimer;
    std::uint32_t m_droppedBlocks = 0; // already reported
};

// Sizes of everything allocated at start-up, record lengths and complexity.
void logFixedSizes();

} // namespace scope
