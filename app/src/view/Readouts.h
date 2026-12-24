#pragma once

#include "common/Results.h"
#include "view/FrameCounter.h"

#include <QElapsedTimer>
#include <QObject>
#include <QString>

namespace scope {

struct ChannelReadout {
    Q_GADGET
    Q_PROPERTY(QString vpp MEMBER vpp)
    Q_PROPERTY(QString vrms MEMBER vrms)
    Q_PROPERTY(QString frequency MEMBER frequency)

public:
    QString vpp = "---";
    QString vrms = "---";
    QString frequency = "---";
};

// The numbers on the screen, as text.
class Readouts : public QObject
{
    Q_OBJECT
    Q_PROPERTY(scope::ChannelReadout channel1 READ channel1 NOTIFY measurementsChanged)
    Q_PROPERTY(scope::ChannelReadout channel2 READ channel2 NOTIFY measurementsChanged)
    // Empty while stopped: showing a number would itself draw a frame.
    Q_PROPERTY(QString frameRate READ frameRate NOTIFY frameRateChanged)

public:
    using QObject::QObject;

    ChannelReadout channel1() const { return m_channels[0]; }
    ChannelReadout channel2() const { return m_channels[1]; }
    QString frameRate() const { return m_frameRate; }

    void setMeasurements(const MeasurementSet &set);

    // Begins a new measuring period. Not running clears the rate.
    void restartFrameRate(const FrameCounter &counter, bool running);
    // Shows the rate since the last call or restart.
    void updateFrameRate(const FrameCounter &counter);

signals:
    void measurementsChanged();
    void frameRateChanged();

private:
    void setFrameRate(const QString &text);

    std::array<ChannelReadout, kChannels> m_channels;
    QString m_frameRate;
    QElapsedTimer m_period;
    std::uint32_t m_framesAtStart = 0;
};

} // namespace scope
