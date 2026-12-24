#pragma once

#include "acquisition/SignalPath.h"
#include "control/SettingsModel.h"
#include "view/FrameCounter.h"

#include <QElapsedTimer>
#include <QTimer>

#include <functional>

namespace scope {

struct StatsSample {
    quint64 sequence = 0;
    double fps = 0.0;
    bool live = false;
    bool running = false;
    double timebaseSeconds = 0.0; // per division
    double acquisitionsPerSecond = 0.0;
    quint32 droppedBlocks = 0; // since the start
    QString renderer;
};

// One line of JSON, always shorter than a pipe takes in one piece.
QByteArray formatStats(const StatsSample &sample);

// Replaces the file in one step, so readers never see half a line.
bool replaceFile(const QString &path, const QByteArray &content);

// Removes the line of an earlier run. False if the file could not be written later.
bool prepareFile(const QString &path);

// Tells whether the panel ran at 2 ms/div or faster for a whole period, which is
// when the frame-rate target applies.
class LiveTracker : public QObject
{
    Q_OBJECT

public:
    explicit LiveTracker(const SettingsModel &settings, QObject *parent = nullptr);
    // The result for the period that ends now; begins the next one.
    bool endPeriod();

private:
    bool liveNow() const;

    const SettingsModel &m_settings;
    bool m_live;
};

// Once per second, describes the panel in one line.
class StatsPublisher : public QObject
{
    Q_OBJECT

public:
    // Delivers a line, or returns false at once if it cannot.
    using Writer = std::function<bool(const QByteArray &)>;

    StatsPublisher(const SettingsModel &settings, const SignalPath &signalPath,
                   const FrameCounter &frames, Writer writer, QObject *parent = nullptr);

    void start();
    void publish(); // called by the timer
    void setRenderer(const QString &name) { m_renderer = name; }

private:
    void beginPeriod();

    const SettingsModel &m_settings;
    const SignalPath &m_signalPath;
    const FrameCounter &m_frames;
    const Writer m_writer;
    LiveTracker m_live;
    QTimer m_timer;
    QElapsedTimer m_period;
    QString m_renderer;
    quint64 m_sequence = 0;
    std::uint32_t m_framesAtStart = 0;
    std::uint32_t m_acquisitionsAtStart = 0;
    quint64 m_undelivered = 0; // in a row
};

} // namespace scope
