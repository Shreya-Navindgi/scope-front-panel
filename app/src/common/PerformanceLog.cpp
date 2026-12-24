#include "common/PerformanceLog.h"

#include "acquisition/SignalGenerator.h"
#include "common/Log.h"
#include "common/ProcessMemory.h"
#include "processing/Decimator.h"

#include <QElapsedTimer>

namespace scope {
namespace {

using namespace std::chrono_literals;

QString describe(const char *name, const StageTimer::Summary &s)
{
    return QString("%1 %2x avg %3 max %4 us")
        .arg(name)
        .arg(s.count)
        .arg(s.averageUs, 0, 'f', 0)
        .arg(s.maximumUs, 0, 'f', 0);
}

} // namespace

PerformanceLog::PerformanceLog(SignalPath &signalPath, FrameCounter &frames, QObject *parent)
    : QObject(parent)
    , m_signalPath(signalPath)
    , m_frames(frames)
{
    m_summaryTimer.setInterval(1s);
    connect(&m_summaryTimer, &QTimer::timeout, this, &PerformanceLog::logSummary);
    m_memoryTimer.setInterval(10s);
    connect(&m_memoryTimer, &QTimer::timeout, this, &PerformanceLog::logMemory);
}

void PerformanceLog::start()
{
    logMemory();
    m_summaryTimer.start();
    m_memoryTimer.start();
}

void PerformanceLog::logSummary()
{
    const RecordProcessor::Sizes sizes = m_signalPath.lastDecimation();
    const QStringList parts{
        describe("generate", m_signalPath.generationTime().take()),
        describe("search", m_signalPath.searchTime().take()),
        describe("decimate", m_signalPath.decimationTime().take()),
        describe("measure", m_signalPath.measurementTime().take()),
        describe("frame", m_frames.interval().take()),
        describe("draw", m_frames.drawing().take()),
        QString("last record %1 -> %2 points").arg(sizes.input).arg(sizes.output),
    };
    qCInfo(lcPerformance).noquote() << parts.join("; ");

    const std::uint32_t dropped = m_signalPath.droppedBlocks();
    if (dropped != m_droppedBlocks) {
        qCWarning(lcSignal, "%u blocks dropped because the buffers were full, %u since the start",
                  dropped - m_droppedBlocks, dropped);
        m_droppedBlocks = dropped;
    }
    const StageTimer::Summary late = m_signalPath.lateness().take();
    if (late.count > 0)
        qCWarning(lcSignal, "%u blocks generated more than one block late, at worst %.1f ms",
                  late.count, late.maximumUs / 1000.0);
}

void PerformanceLog::logMemory()
{
    QElapsedTimer timer;
    timer.start();
    if (const auto memory = readProcessMemory())
        qCInfo(lcMemory, "RSS %lld KB, USS %lld KB, of which written %lld KB (read in %.1f ms)",
                qlonglong(memory->rssKb), qlonglong(memory->ussKb),
                qlonglong(memory->privateDirtyKb), double(timer.nsecsElapsed()) * 1e-6);
    else
        qCWarning(lcMemory, "memory use is not available");
}

void logFixedSizes()
{
    const auto buffer = [](const char *name, std::size_t bytes) {
        qCInfo(lcStartup, "buffer: %s, %zu bytes", name, bytes);
        return bytes;
    };
    std::size_t total = 0;
    total += buffer("ring buffers", kChannels * kRingCapacity * sizeof(float));
    total += buffer("display frames", sizeof(LatestValue<DisplayFrame>));
    total += buffer("waveform vertices, without Qt's copies", kChannels * kMaxPoints * 2 * sizeof(float));
    total += buffer("sine and noise tables", SignalGenerator::kTableBytes);
    total += buffer("measurements", sizeof(LatestValue<MeasurementSet>));
    total += buffer("settings snapshots",
                    sizeof(LatestValue<GeneratorSettings>) + sizeof(LatestValue<AcquisitionSettings>));
    total += buffer("worker stacks", 2 * SignalPath::kWorkerStackSize);
    qCInfo(lcStartup, "buffer total: %zu bytes, fixed while the app runs", total);

    for (std::size_t i = 0; i < kPresetCount; ++i) {
        const std::uint32_t length = recordLength(i);
        qCInfo(lcStartup, "record at %u us/div: %u samples -> %u points per channel",
               kTimebaseMicroseconds[i], length, usesColumnPairs(length) ? kMaxPoints : length);
    }
    qCInfo(lcStartup, "complexity: generation and trigger search O(1) per sample; decimation O(n) "
                      "and measurement O(n), two passes, in the record length; memory O(1)");
}

} // namespace scope
