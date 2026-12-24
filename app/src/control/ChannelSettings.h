#pragma once

#include "common/Settings.h"

#include <QObject>
#include <QStringList>

namespace scope {

// One channel's display and signal settings. Stepped values are held as an
// index into their 1-2-5 table, so they cannot leave their range.
class ChannelSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(int voltsPerDivIndex READ voltsPerDivIndex WRITE setVoltsPerDivIndex NOTIFY voltsPerDivChanged)
    Q_PROPERTY(QString voltsPerDivText READ voltsPerDivText NOTIFY voltsPerDivChanged)
    Q_PROPERTY(int signalType READ signalType WRITE setSignalType NOTIFY signalTypeChanged)
    Q_PROPERTY(QStringList signalTypeNames READ signalTypeNames CONSTANT)
    Q_PROPERTY(int frequencyIndex READ frequencyIndex WRITE setFrequencyIndex NOTIFY frequencyChanged)
    Q_PROPERTY(QString frequencyText READ frequencyText NOTIFY frequencyChanged)
    Q_PROPERTY(int amplitudeIndex READ amplitudeIndex WRITE setAmplitudeIndex NOTIFY amplitudeChanged)
    Q_PROPERTY(QString amplitudeText READ amplitudeText NOTIFY amplitudeChanged)

public:
    ChannelSettings(SignalType type, int amplitudeIndex, QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    int voltsPerDivIndex() const { return m_voltsPerDivIndex; }
    int signalType() const { return int(m_signalType); } // a SignalType
    int frequencyIndex() const { return m_frequencyIndex; }
    int amplitudeIndex() const { return m_amplitudeIndex; }

    double voltsPerDiv() const;
    ChannelSignal signal() const;

    QString voltsPerDivText() const;
    QStringList signalTypeNames() const;
    QString frequencyText() const;
    QString amplitudeText() const;

    // Values outside the allowed set are ignored.
    void setEnabled(bool enabled);
    void setVoltsPerDivIndex(int index);
    void setSignalType(int type);
    void setFrequencyIndex(int index);
    void setAmplitudeIndex(int index);

    // Move by whole 1-2-5 steps, stopping at the ends.
    Q_INVOKABLE void stepVoltsPerDiv(int steps);
    Q_INVOKABLE void stepFrequency(int steps);
    Q_INVOKABLE void stepAmplitude(int steps);

signals:
    void enabledChanged();
    void voltsPerDivChanged();
    void signalTypeChanged();
    void frequencyChanged();
    void amplitudeChanged();

private:
    bool m_enabled = true;
    int m_voltsPerDivIndex = 6; // 1 V/div
    SignalType m_signalType;
    int m_frequencyIndex = 6; // 1 kHz
    int m_amplitudeIndex;
};

} // namespace scope
