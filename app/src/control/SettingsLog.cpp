#include "control/SettingsLog.h"

#include "common/Log.h"
#include "processing/Decimator.h"

namespace scope {

QList<NamedValue> describeSettings(const SettingsModel &settings)
{
    const std::uint32_t length = recordLength(std::size_t(settings.timebaseIndex()));
    QList<NamedValue> list{
        {"run state", settings.running() ? "running" : "stopped"},
        {"timebase",
         QString("%1 (record %2 samples, %3 points)")
             .arg(settings.timebaseText())
             .arg(length)
             .arg(usesColumnPairs(length) ? kMaxPoints : length)},
        {"trigger source", QString("CH%1").arg(settings.triggerSource() + 1)},
        {"trigger level", settings.triggerLevelText()},
        {"trigger edge", settings.triggerFalling() ? "falling" : "rising"},
        {"trigger mode", settings.triggerNormal() ? "Normal" : "Auto"},
    };
    for (std::size_t c = 0; c < kChannels; ++c) {
        const ChannelSettings &channel = settings.channel(c);
        const QString prefix = QString("CH%1 ").arg(c + 1);
        list << NamedValue{prefix + "display", channel.enabled() ? "on" : "off"}
             << NamedValue{prefix + "scale", channel.voltsPerDivText()}
             << NamedValue{prefix + "signal", channel.signalTypeNames().at(channel.signalType())}
             << NamedValue{prefix + "frequency", channel.frequencyText()}
             << NamedValue{prefix + "amplitude", channel.amplitudeText()};
    }
    return list;
}

SettingsLog::SettingsLog(const SettingsModel &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_last(describeSettings(settings))
{
    for (const NamedValue &item : std::as_const(m_last))
        qCInfo(lcSettings, "%s: %s", qUtf8Printable(item.name), qUtf8Printable(item.value));
    connect(&settings, &SettingsModel::changed, this, &SettingsLog::logChanges);
}

void SettingsLog::logChanges()
{
    const QList<NamedValue> now = describeSettings(m_settings);
    for (qsizetype i = 0; i < now.size(); ++i) {
        if (now[i].value != m_last[i].value)
            qCInfo(lcSettings, "%s: %s -> %s", qUtf8Printable(now[i].name),
                   qUtf8Printable(m_last[i].value), qUtf8Printable(now[i].value));
    }
    m_last = now;
}

} // namespace scope
