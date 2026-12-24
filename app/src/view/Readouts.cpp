#include "view/Readouts.h"

#include "control/Format.h"

namespace scope {

void Readouts::setMeasurements(const MeasurementSet &set)
{
    for (std::size_t c = 0; c < kChannels; ++c) {
        const ChannelMeasurement &m = set.channels[c];
        m_channels[c] = m.valid ? ChannelReadout{formatValue(double(m.vpp), "V", 3),
                                                 formatValue(double(m.vrms), "V", 3),
                                                 formatValue(double(m.frequency), "Hz", 4)}
                                : ChannelReadout{};
    }
    emit measurementsChanged();
}

void Readouts::restartFrameRate(const FrameCounter &counter, bool running)
{
    m_framesAtStart = counter.total();
    m_period.start();
    if (!running)
        setFrameRate({});
}

void Readouts::updateFrameRate(const FrameCounter &counter)
{
    const double seconds = double(m_period.nsecsElapsed()) * 1e-9;
    const std::uint32_t frames = counter.total() - m_framesAtStart;
    restartFrameRate(counter, true);
    setFrameRate(QStringLiteral("%1 fps").arg(qRound(frames / seconds)));
}

void Readouts::setFrameRate(const QString &text)
{
    if (text == m_frameRate)
        return;
    m_frameRate = text;
    emit frameRateChanged();
}

} // namespace scope
