#include "control/SettingsModel.h"

#include "control/Format.h"
#include "control/Steps.h"

#include <cmath>

namespace scope {
namespace {

constexpr double kLevelStepsPerDivision = 10.0;
constexpr double kLevelLimitDivisions = kVerticalDivisions / 2.0;

} // namespace

// A 1 V sine and a 2 V square: a --glitch spike of 3 V stands above both and
// still fits on the screen.
SettingsModel::SettingsModel(QObject *parent)
    : QObject(parent)
    , m_channels{{{SignalType::Sine, 6}, {SignalType::Square, 7}}}
{
    // Connected first, so the level is already valid when others hear of the change.
    connect(this, &SettingsModel::triggerSourceChanged, this, &SettingsModel::keepTriggerLevelVisible);
    for (ChannelSettings &channel : m_channels) {
        connect(&channel, &ChannelSettings::voltsPerDivChanged, this,
                &SettingsModel::keepTriggerLevelVisible);
        connect(&channel, &ChannelSettings::enabledChanged, this, &SettingsModel::noteChange);
        connect(&channel, &ChannelSettings::voltsPerDivChanged, this, &SettingsModel::noteChange);
        connect(&channel, &ChannelSettings::signalTypeChanged, this, &SettingsModel::noteChange);
        connect(&channel, &ChannelSettings::frequencyChanged, this, &SettingsModel::noteChange);
        connect(&channel, &ChannelSettings::amplitudeChanged, this, &SettingsModel::noteChange);
    }
    connect(this, &SettingsModel::timebaseChanged, this, &SettingsModel::noteChange);
    connect(this, &SettingsModel::triggerLevelChanged, this, &SettingsModel::noteChange);
    connect(this, &SettingsModel::triggerSourceChanged, this, &SettingsModel::noteChange);
    connect(this, &SettingsModel::triggerEdgeChanged, this, &SettingsModel::noteChange);
    connect(this, &SettingsModel::triggerModeChanged, this, &SettingsModel::noteChange);
    connect(this, &SettingsModel::runningChanged, this, &SettingsModel::noteChange);
}

void SettingsModel::noteChange()
{
    ++m_revision;
    emit changed();
}

QString SettingsModel::timebaseText() const
{
    return formatPreset(kTimebaseMicroseconds[std::size_t(m_timebaseIndex)] * 1e-6, "s/div");
}

QString SettingsModel::triggerLevelText() const
{
    return formatValue(m_triggerLevel, "V", 3);
}

void SettingsModel::setTimebaseIndex(int index)
{
    if (assignIndex(m_timebaseIndex, index, kTimebaseMicroseconds))
        emit timebaseChanged();
}

void SettingsModel::setTriggerLevel(double volts)
{
    if (!std::isfinite(volts))
        return;
    const double limit = kLevelLimitDivisions * channel(std::size_t(m_triggerSource)).voltsPerDiv();
    volts = std::clamp(volts, -limit, limit);
    if (volts == m_triggerLevel)
        return;
    m_triggerLevel = volts;
    emit triggerLevelChanged();
}

void SettingsModel::setTriggerSource(int source)
{
    if (source == m_triggerSource || source < 0 || source >= int(kChannels))
        return;
    m_triggerSource = source;
    emit triggerSourceChanged();
}

void SettingsModel::setTriggerFalling(bool falling)
{
    if (falling == m_triggerFalling)
        return;
    m_triggerFalling = falling;
    emit triggerEdgeChanged();
}

void SettingsModel::setTriggerNormal(bool normal)
{
    if (normal == m_triggerNormal)
        return;
    m_triggerNormal = normal;
    emit triggerModeChanged();
}

void SettingsModel::setRunning(bool running)
{
    if (running == m_running)
        return;
    m_running = running;
    emit runningChanged();
}

void SettingsModel::stepTimebase(int steps)
{
    setTimebaseIndex(steppedIndex(m_timebaseIndex, steps, kTimebaseMicroseconds));
}

void SettingsModel::stepTriggerLevel(int steps)
{
    // Whole steps, so repeated presses cannot add up rounding errors.
    const double step = channel(std::size_t(m_triggerSource)).voltsPerDiv() / kLevelStepsPerDivision;
    setTriggerLevel((std::round(m_triggerLevel / step) + steps) * step);
}

AcquisitionSettings SettingsModel::acquisitionSettings() const
{
    AcquisitionSettings settings;
    settings.timebaseIndex = std::uint8_t(m_timebaseIndex);
    settings.triggerSource = std::uint8_t(m_triggerSource);
    settings.edge = m_triggerFalling ? TriggerEdge::Falling : TriggerEdge::Rising;
    settings.mode = m_triggerNormal ? TriggerMode::Normal : TriggerMode::Auto;
    settings.running = m_running;
    settings.triggerLevel = float(m_triggerLevel);
    for (std::size_t c = 0; c < kChannels; ++c)
        settings.voltsPerDiv[c] = float(m_channels[c].voltsPerDiv());
    return settings;
}

GeneratorSettings SettingsModel::generatorSettings(bool glitch) const
{
    GeneratorSettings settings;
    for (std::size_t c = 0; c < kChannels; ++c)
        settings.channels[c] = m_channels[c].signal();
    settings.glitch = glitch;
    return settings;
}

} // namespace scope
