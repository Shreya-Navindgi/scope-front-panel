#include "common/StatsPublisher.h"

#include "common/Log.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>
#include <cstdio>

#include <fcntl.h>
#include <unistd.h>

namespace scope {
namespace {

using namespace std::chrono_literals;
constexpr std::uint32_t kLiveTimebaseUs = 2000; // per division
constexpr int kMaxRendererLength = 200;

double oneDecimal(double value)
{
    return std::round(value * 10.0) / 10.0;
}

} // namespace

QByteArray formatStats(const StatsSample &sample)
{
    const QJsonObject object{
        {"seq", qint64(sample.sequence)},
        {"fps", oneDecimal(sample.fps)},
        {"live", sample.live},
        {"state", sample.running ? "running" : "stopped"},
        {"timebase_s_div", sample.timebaseSeconds},
        {"acq_per_s", oneDecimal(sample.acquisitionsPerSecond)},
        {"dropped_blocks", qint64(sample.droppedBlocks)},
        {"renderer", sample.renderer.left(kMaxRendererLength)},
    };
    return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
}

bool replaceFile(const QString &path, const QByteArray &content)
{
    // Not forced to disk: that could wait, and the file belongs in /dev/shm.
    const QByteArray target = QFile::encodeName(path);
    const QByteArray temporary = target + ".tmp";
    const int file = ::open(temporary.constData(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (file < 0)
        return false;
    const bool written =
        ::write(file, content.constData(), std::size_t(content.size())) == ssize_t(content.size());
    ::close(file);
    return written && std::rename(temporary.constData(), target.constData()) == 0;
}

bool prepareFile(const QString &path)
{
    return replaceFile(path, {}) && QFile::remove(path);
}

LiveTracker::LiveTracker(const SettingsModel &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_live(liveNow())
{
    connect(&settings, &SettingsModel::changed, this, [this] { m_live = m_live && liveNow(); });
}

bool LiveTracker::liveNow() const
{
    return m_settings.running()
        && kTimebaseMicroseconds[std::size_t(m_settings.timebaseIndex())] <= kLiveTimebaseUs;
}

bool LiveTracker::endPeriod()
{
    const bool result = m_live;
    m_live = liveNow();
    return result;
}

StatsPublisher::StatsPublisher(const SettingsModel &settings, const SignalPath &signalPath,
                               const FrameCounter &frames, Writer writer, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_signalPath(signalPath)
    , m_frames(frames)
    , m_writer(std::move(writer))
    , m_live(settings)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(1s);
    connect(&m_timer, &QTimer::timeout, this, &StatsPublisher::publish);
    beginPeriod();
}

void StatsPublisher::start()
{
    m_live.endPeriod();
    beginPeriod();
    m_timer.start();
}

void StatsPublisher::beginPeriod()
{
    m_period.start();
    m_framesAtStart = m_frames.total();
    m_acquisitionsAtStart = m_signalPath.acquisitions();
}

void StatsPublisher::publish()
{
    const double seconds = double(m_period.nsecsElapsed()) * 1e-9;
    StatsSample sample;
    sample.sequence = ++m_sequence;
    sample.fps = (m_frames.total() - m_framesAtStart) / seconds;
    // Before the first frame, the display was still starting.
    sample.live = m_live.endPeriod() && m_framesAtStart > 0;
    sample.running = m_settings.running();
    sample.timebaseSeconds = kTimebaseMicroseconds[std::size_t(m_settings.timebaseIndex())] / 1e6;
    sample.acquisitionsPerSecond = (m_signalPath.acquisitions() - m_acquisitionsAtStart) / seconds;
    sample.droppedBlocks = m_signalPath.droppedBlocks();
    sample.renderer = m_renderer;
    beginPeriod();

    // Reported when it starts and when it ends, not every second.
    if (!m_writer(formatStats(sample))) {
        if (++m_undelivered == 1)
            qCWarning(lcStats, "line %llu dropped: the reader is not keeping up",
                      qulonglong(m_sequence));
    } else if (m_undelivered > 0) {
        qCWarning(lcStats, "delivering again after %llu dropped lines", qulonglong(m_undelivered));
        m_undelivered = 0;
    }
}

} // namespace scope
