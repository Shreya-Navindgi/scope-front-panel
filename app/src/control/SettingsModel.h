#pragma once

#include "control/ChannelSettings.h"

#include <array>

namespace scope {

// Every instrument setting, with its steps and limits. Lives on the GUI thread;
// the worker threads receive snapshots. QML and the soak driver use the same
// functions, so neither needs rules of its own.
class SettingsModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(scope::ChannelSettings *channel1 READ channel1 CONSTANT)
    Q_PROPERTY(scope::ChannelSettings *channel2 READ channel2 CONSTANT)
    Q_PROPERTY(int timebaseIndex READ timebaseIndex WRITE setTimebaseIndex NOTIFY timebaseChanged)
    Q_PROPERTY(QString timebaseText READ timebaseText NOTIFY timebaseChanged)
    Q_PROPERTY(double triggerLevel READ triggerLevel WRITE setTriggerLevel NOTIFY triggerLevelChanged)
    Q_PROPERTY(QString triggerLevelText READ triggerLevelText NOTIFY triggerLevelChanged)
    Q_PROPERTY(int triggerSource READ triggerSource WRITE setTriggerSource NOTIFY triggerSourceChanged)
    Q_PROPERTY(bool triggerFalling READ triggerFalling WRITE setTriggerFalling NOTIFY triggerEdgeChanged)
    Q_PROPERTY(bool triggerNormal READ triggerNormal WRITE setTriggerNormal NOTIFY triggerModeChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit SettingsModel(QObject *parent = nullptr);

    ChannelSettings *channel1() { return &m_channels[0]; }
    ChannelSettings *channel2() { return &m_channels[1]; }
    const ChannelSettings &channel(std::size_t index) const { return m_channels[index]; }

    int timebaseIndex() const { return m_timebaseIndex; }
    double triggerLevel() const { return m_triggerLevel; } // volts
    int triggerSource() const { return m_triggerSource; }  // 0 or 1
    bool triggerFalling() const { return m_triggerFalling; }
    bool triggerNormal() const { return m_triggerNormal; } // false: Auto
    bool running() const { return m_running; }
    int revision() const { return m_revision; } // rises with every change

    QString timebaseText() const;
    QString triggerLevelText() const;

    void setTimebaseIndex(int index);
    void setTriggerLevel(double volts); // limited to the visible +-4 divisions
    void setTriggerSource(int source);
    void setTriggerFalling(bool falling);
    void setTriggerNormal(bool normal);
    void setRunning(bool running);

    Q_INVOKABLE void stepTimebase(int steps);
    Q_INVOKABLE void stepTriggerLevel(int steps); // 0.1 division each

    AcquisitionSettings acquisitionSettings() const;
    GeneratorSettings generatorSettings(bool glitch) const;

signals:
    void timebaseChanged();
    void triggerLevelChanged();
    void triggerSourceChanged();
    void triggerEdgeChanged();
    void triggerModeChanged();
    void runningChanged();
    void changed(); // after any of the above, or any channel setting

private:
    void noteChange();
    void keepTriggerLevelVisible() { setTriggerLevel(m_triggerLevel); }

    std::array<ChannelSettings, kChannels> m_channels;
    int m_timebaseIndex = 6; // 1 ms/div
    double m_triggerLevel = 0.0;
    int m_triggerSource = 0;
    bool m_triggerFalling = false;
    bool m_triggerNormal = false;
    bool m_running = true;
    int m_revision = 0;
};

} // namespace scope
