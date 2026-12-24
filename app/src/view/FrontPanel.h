#pragma once

#include "acquisition/SignalPath.h"
#include "control/SettingsModel.h"
#include "view/Readouts.h"

#include <QTimer>
#include <QtQmlIntegration>

class QQuickWindow;

namespace scope {

// Connects the settings, the signal path and the screen. The only object QML is
// given. Lives on the GUI thread and must outlive the window.
class FrontPanel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")
    Q_PROPERTY(scope::SettingsModel *settings READ settings CONSTANT)
    Q_PROPERTY(scope::Readouts *readouts READ readouts CONSTANT)

public:
    explicit FrontPanel(bool glitch, QObject *parent = nullptr);

    SettingsModel *settings() { return &m_settings; }
    Readouts *readouts() { return &m_readouts; }

    void start(); // starts the signal path; call once
    void setWindow(QQuickWindow *window);

    SignalPath &signalPath() { return m_signalPath; }
    FrameCounter &frameCounter() { return m_frameCounter; }

    // Read by the waveform item during sync only.
    LatestValue<DisplayFrame> &frames() { return m_signalPath.frames(); }

signals:
    void frameWaiting(); // a new record is ready to be drawn

private:
    void sendSettings();
    void onRunningChanged();
    void onFrameShown();
    void checkForFrame();
    void requestFrame();
    void pollResults();

    const bool m_glitch;
    SettingsModel m_settings;
    Readouts m_readouts;
    FrameCounter m_frameCounter;
    SignalPath m_signalPath;
    QTimer m_resultTimer;
    QTimer m_frameRateTimer;
    QQuickWindow *m_window = nullptr;
};

} // namespace scope
