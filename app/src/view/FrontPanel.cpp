#include "view/FrontPanel.h"

#include <QQuickWindow>

namespace scope {
namespace {

using namespace std::chrono_literals;
constexpr auto kResultInterval = 200ms; // at most 5 readout updates per second
constexpr auto kFrameRateInterval = 1000ms;

} // namespace

FrontPanel::FrontPanel(bool glitch, QObject *parent)
    : QObject(parent)
    , m_glitch(glitch)
{
    connect(&m_settings, &SettingsModel::changed, this, &FrontPanel::sendSettings);
    connect(&m_settings, &SettingsModel::runningChanged, this, &FrontPanel::onRunningChanged);

    // Precise, because a coarse timer may fire early and exceed the limit.
    m_resultTimer.setTimerType(Qt::PreciseTimer);
    m_resultTimer.setInterval(kResultInterval);
    connect(&m_resultTimer, &QTimer::timeout, this, &FrontPanel::pollResults);

    m_frameRateTimer.setInterval(kFrameRateInterval);
    connect(&m_frameRateTimer, &QTimer::timeout, this,
            [this] { m_readouts.updateFrameRate(m_frameCounter); });
}

void FrontPanel::start()
{
    sendSettings();
    m_signalPath.start();
    m_resultTimer.start();
    onRunningChanged();
}

void FrontPanel::setWindow(QQuickWindow *window)
{
    m_window = window;
    // Emitted on the render thread: counted there, then handled on this thread.
    connect(window, &QQuickWindow::frameSwapped, this, [this] { m_frameCounter.add(); },
            Qt::DirectConnection);
    connect(window, &QQuickWindow::frameSwapped, this, &FrontPanel::onFrameShown,
            Qt::QueuedConnection);
    connect(window, &QQuickWindow::beforeSynchronizing, this,
            [this] { m_frameCounter.beginDrawing(); }, Qt::DirectConnection);
    connect(window, &QQuickWindow::afterRendering, this, [this] { m_frameCounter.endDrawing(); },
            Qt::DirectConnection);
    connect(window, &QObject::destroyed, this, [this] { m_window = nullptr; });
    requestFrame();
}

void FrontPanel::sendSettings()
{
    m_signalPath.setGenerator(m_settings.generatorSettings(m_glitch));
    m_signalPath.setAcquisition(m_settings.acquisitionSettings());
}

void FrontPanel::onRunningChanged()
{
    const bool running = m_settings.running();
    m_frameCounter.setRunning(running);
    m_readouts.restartFrameRate(m_frameCounter, running);
    if (running) {
        m_frameRateTimer.start();
        requestFrame();
    } else {
        m_frameRateTimer.stop();
    }
}

// While running, every frame asks for the next, so the frame rate shows the
// health of the display and not how often records arrive.
void FrontPanel::onFrameShown()
{
    checkForFrame();
    if (m_settings.running())
        requestFrame();
}

void FrontPanel::checkForFrame()
{
    if (m_signalPath.frames().hasNew())
        emit frameWaiting();
}

void FrontPanel::requestFrame()
{
    if (m_window)
        m_window->update();
}

void FrontPanel::pollResults()
{
    if (m_signalPath.measurements().update())
        m_readouts.setMeasurements(m_signalPath.measurements().value());
    // A record finished just as Stop was pressed has no next frame to show it.
    checkForFrame();
}

} // namespace scope
