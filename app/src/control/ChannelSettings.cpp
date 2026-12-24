#include "control/ChannelSettings.h"

#include "control/Format.h"
#include "control/Steps.h"

namespace scope {

ChannelSettings::ChannelSettings(SignalType type, int amplitudeIndex, QObject *parent)
    : QObject(parent)
    , m_signalType(type)
    , m_amplitudeIndex(amplitudeIndex)
{
}

double ChannelSettings::voltsPerDiv() const
{
    return kMillivoltsPerDiv[std::size_t(m_voltsPerDivIndex)] / 1000.0;
}

ChannelSignal ChannelSettings::signal() const
{
    return {m_signalType, std::uint8_t(m_frequencyIndex),
            float(kAmplitudeMillivolts[std::size_t(m_amplitudeIndex)]) / 1000.0f};
}

QString ChannelSettings::voltsPerDivText() const
{
    return formatPreset(kMillivoltsPerDiv[std::size_t(m_voltsPerDivIndex)] * 1e-3, "V/div");
}

QStringList ChannelSettings::signalTypeNames() const
{
    return {"Sine", "Square", "Noisy"}; // in the order of SignalType
}

QString ChannelSettings::frequencyText() const
{
    return formatPreset(kFrequencyHz[std::size_t(m_frequencyIndex)], "Hz");
}

QString ChannelSettings::amplitudeText() const
{
    return formatPreset(kAmplitudeMillivolts[std::size_t(m_amplitudeIndex)] * 1e-3, "V");
}

void ChannelSettings::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit enabledChanged();
}

void ChannelSettings::setVoltsPerDivIndex(int index)
{
    if (assignIndex(m_voltsPerDivIndex, index, kMillivoltsPerDiv))
        emit voltsPerDivChanged();
}

void ChannelSettings::setSignalType(int type)
{
    if (type == int(m_signalType) || type < int(SignalType::Sine) || type > int(SignalType::NoisySine))
        return;
    m_signalType = SignalType(type);
    emit signalTypeChanged();
}

void ChannelSettings::setFrequencyIndex(int index)
{
    if (assignIndex(m_frequencyIndex, index, kFrequencyHz))
        emit frequencyChanged();
}

void ChannelSettings::setAmplitudeIndex(int index)
{
    if (assignIndex(m_amplitudeIndex, index, kAmplitudeMillivolts))
        emit amplitudeChanged();
}

void ChannelSettings::stepVoltsPerDiv(int steps)
{
    setVoltsPerDivIndex(steppedIndex(m_voltsPerDivIndex, steps, kMillivoltsPerDiv));
}

void ChannelSettings::stepFrequency(int steps)
{
    setFrequencyIndex(steppedIndex(m_frequencyIndex, steps, kFrequencyHz));
}

void ChannelSettings::stepAmplitude(int steps)
{
    setAmplitudeIndex(steppedIndex(m_amplitudeIndex, steps, kAmplitudeMillivolts));
}

} // namespace scope
