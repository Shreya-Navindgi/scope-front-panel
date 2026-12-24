#include "control/SoakDriver.h"

#include "common/Log.h"

#include <cmath>

namespace scope {
namespace {

// One of count values, but never the current one.
int otherThan(int current, int count, std::uint32_t choice)
{
    return (current + 1 + int(choice % std::uint32_t(count - 1))) % count;
}

} // namespace

SoakStep SoakSequence::next()
{
    // Not std::uniform_int_distribution, whose results differ between libraries.
    SoakStep step;
    step.delayMs = kMinDelayMs + int(m_random() % std::uint32_t(kMaxDelayMs - kMinDelayMs + 1));
    step.kind = SoakStep::Kind(m_random() % std::uint32_t(SoakStep::kKinds));
    step.choice = std::uint32_t(m_random());
    return step;
}

SoakDriver::SoakDriver(SettingsModel &settings, std::uint32_t seed, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_seed(seed)
    , m_sequence(seed)
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        const QString change = apply(m_step);
        qCInfo(lcSoak, "change %d after %d ms: %s", ++m_count, m_step.delayMs, qUtf8Printable(change));
        schedule();
    });
}

void SoakDriver::start()
{
    qCInfo(lcSoak, "started with seed %u: one change every %d to %d ms", m_seed,
           SoakSequence::kMinDelayMs, SoakSequence::kMaxDelayMs);
    schedule();
}

void SoakDriver::schedule()
{
    m_step = m_sequence.next();
    m_timer.start(m_step.delayMs);
}

QString SoakDriver::apply(const SoakStep &step)
{
    if (!m_settings.running()) {
        m_settings.setRunning(true);
        return "run";
    }

    // Channel settings use one bit of the choice for the channel.
    const int channelNumber = int(step.choice % 2) + 1;
    ChannelSettings &channel = channelNumber == 1 ? *m_settings.channel1() : *m_settings.channel2();
    const std::uint32_t choice = step.choice / 2;

    switch (step.kind) {
    case SoakStep::Timebase:
        m_settings.setTimebaseIndex(otherThan(m_settings.timebaseIndex(), int(kPresetCount), choice));
        return "timebase " + m_settings.timebaseText();
    case SoakStep::VoltsPerDiv:
        channel.setVoltsPerDivIndex(
            otherThan(channel.voltsPerDivIndex(), int(kMillivoltsPerDiv.size()), choice));
        return QString("CH%1 %2").arg(channelNumber).arg(channel.voltsPerDivText());
    case SoakStep::Signal: {
        const QStringList names = channel.signalTypeNames();
        channel.setSignalType(otherThan(channel.signalType(), int(names.size()), choice));
        return QString("CH%1 signal %2").arg(channelNumber).arg(names[channel.signalType()]);
    }
    case SoakStep::TriggerLevel: {
        // In steps of 0.1 division over the visible range of 8 divisions.
        constexpr int kSteps = int(kVerticalDivisions) * 10 + 1;
        const double size =
            m_settings.channel(std::size_t(m_settings.triggerSource())).voltsPerDiv() / 10.0;
        const int current = int(std::lround(m_settings.triggerLevel() / size)) + kSteps / 2;
        m_settings.setTriggerLevel((otherThan(current, kSteps, choice) - kSteps / 2) * size);
        return "trigger level " + m_settings.triggerLevelText();
    }
    case SoakStep::TriggerSource:
        m_settings.setTriggerSource(1 - m_settings.triggerSource());
        return QString("trigger source CH%1").arg(m_settings.triggerSource() + 1);
    case SoakStep::TriggerEdge:
        m_settings.setTriggerFalling(!m_settings.triggerFalling());
        return m_settings.triggerFalling() ? "trigger edge falling" : "trigger edge rising";
    case SoakStep::TriggerMode:
        m_settings.setTriggerNormal(!m_settings.triggerNormal());
        return m_settings.triggerNormal() ? "trigger mode Normal" : "trigger mode Auto";
    case SoakStep::RunStop:
        m_settings.setRunning(false);
        return "stop";
    }
    return {};
}

} // namespace scope
