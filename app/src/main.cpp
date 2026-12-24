#include "common/LeakInjector.h"
#include "common/Log.h"
#include "common/Logger.h"
#include "common/NonBlockingWriter.h"
#include "common/Options.h"
#include "common/PerformanceLog.h"
#include "common/StatsPublisher.h"
#include "control/SettingsLog.h"
#include "control/SoakDriver.h"
#include "view/FrontPanel.h"

#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QScreen>
#include <QThread>

#include <csignal>
#include <cstdio>

#include <unistd.h>

using namespace scope;

namespace {

void logOptions(const Options &options)
{
    qCInfo(lcStartup).noquote() << "scope-panel" << QGuiApplication::applicationVersion()
                                << "| process:" << QGuiApplication::applicationPid()
                                << "| command:" << QGuiApplication::arguments().join(' ');
    const QString stats = options.stats == StatsTarget::Stdout ? "stdout"
        : options.stats == StatsTarget::File                   ? "file " + options.statsFile
                                                               : "off";
    qCInfo(lcStartup).noquote()
        << "glitch:" << (options.glitch ? "on" : "off")
        << "| soak:" << (options.soak ? QString("on, seed %1").arg(options.seed) : "off")
        << "| leak:"
        << (options.leakKbPerMinute ? QString("%1 KB/min").arg(*options.leakKbPerMinute) : "off")
        << "| stats:" << stats;
}

void logPlatform()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const QSize size = screen ? screen->size() : QSize();
    qCInfo(lcStartup).noquote() << "Qt" << qVersion() << "| platform plugin:"
                                << QGuiApplication::platformName();
    qCInfo(lcStartup, "screen: %dx%d, scale %.2f, %.1f Hz", size.width(), size.height(),
           screen ? screen->devicePixelRatio() : 0.0, screen ? screen->refreshRate() : 0.0);
}

// Returns the renderer's name. Must run on the thread that renders, where the
// OpenGL context is current.
QString logRendering(QQuickWindow *window)
{
    const QSGRendererInterface *renderer = window->rendererInterface();
    const bool threaded = QThread::currentThread() != qGuiApp->thread();
    const QString backend = QQuickWindow::sceneGraphBackend();
    qCInfo(lcStartup).noquote() << "scene-graph backend:" << (backend.isEmpty() ? "default" : backend)
                                << "| graphics API:"
                                << (renderer->graphicsApi() == QSGRendererInterface::OpenGL
                                        ? "OpenGL" : "not OpenGL")
                                << "| render loop:"
                                << (threaded ? "threaded" : "NOT threaded, although requested");

    const char *name = nullptr;
    const char *version = nullptr;
    if (QOpenGLContext *context = QOpenGLContext::currentContext()) {
        name = reinterpret_cast<const char *>(context->functions()->glGetString(GL_RENDERER));
        version = reinterpret_cast<const char *>(context->functions()->glGetString(GL_VERSION));
    }
    qCInfo(lcStartup, "GL renderer: %s | version: %s", name ? name : "none", version ? version : "none");
    return name ? QString::fromUtf8(name) : QString("none");
}

int fail(const QString &message)
{
    std::fprintf(stderr, "scope-panel: %s\n", qUtf8Printable(message));
    return 1;
}

} // namespace

int main(int argc, char *argv[])
{
    // The render thread keeps the wait for vsync off the GUI thread.
    if (!qEnvironmentVariableIsSet("QSG_RENDER_LOOP"))
        qputenv("QSG_RENDER_LOOP", "threaded");
    // Subpixel text needs a blend colour that the D3D12 driver of WSLg gets wrong,
    // which turns white text yellow. Grey smoothing is also cheaper to draw.
    if (!qEnvironmentVariableIsSet("QSG_DISTANCEFIELD_ANTIALIASING"))
        qputenv("QSG_DISTANCEFIELD_ANTIALIASING", "gray");
    // If the program reading our output ends, carry on.
    std::signal(SIGPIPE, SIG_IGN);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL); // the target has OpenGL ES 2.0

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("scope-panel");
    QGuiApplication::setApplicationVersion(SCOPE_VERSION);

    const Options options = parseOptions(QGuiApplication::arguments());
    if (!options.error.isEmpty())
        return fail(options.error);
    if (!options.helpText.isEmpty() || options.showVersion) {
        std::fputs(options.showVersion ? "scope-panel " SCOPE_VERSION "\n"
                                       : qUtf8Printable(options.helpText),
                   stdout);
        return 0;
    }

    QString logError;
    if (!startLogging(options.logFile, &logError)) {
        if (options.logFileChosen)
            return fail(logError);
        qCWarning(lcStartup).noquote() << logError << "- continuing without a log file";
    }
    logOptions(options);
    logPlatform();
    logFixedSizes();

    // Declared before the engine, so the window is gone before the data it draws.
    FrontPanel panel(options.glitch);
    const SettingsLog settingsLog(*panel.settings());
    PerformanceLog performance(panel.signalPath(), panel.frameCounter());

    NonBlockingWriter standardOutput(STDOUT_FILENO);
    StatsPublisher stats(*panel.settings(), panel.signalPath(), panel.frameCounter(),
                         [&](const QByteArray &line) {
                             return options.stats == StatsTarget::File
                                 ? replaceFile(options.statsFile, line)
                                 : standardOutput.write(line);
                         });
    if (options.stats == StatsTarget::File && !prepareFile(options.statsFile))
        return fail("cannot write stats file " + options.statsFile);

    SoakDriver soak(*panel.settings(), options.seed);
    LeakInjector leak(options.leakKbPerMinute.value_or(0));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"panel", QVariant::fromValue(&panel)}});
    engine.loadFromModule("ScopePanel", "Main");
    if (engine.rootObjects().isEmpty())
        return fail("the screen could not be loaded");
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!window)
        return fail("the screen has no window");

    QObject::connect(window, &QQuickWindow::sceneGraphInitialized, window, [window, &stats] {
        const QString renderer = logRendering(window);
        QMetaObject::invokeMethod(&stats, [&stats, renderer] { stats.setRenderer(renderer); });
    }, Qt::DirectConnection);
    panel.setWindow(window);
    panel.start();
    performance.start();
    if (options.stats != StatsTarget::Off)
        stats.start();
    if (options.soak)
        soak.start();
    if (options.leakKbPerMinute)
        leak.start();
    // Shown only now, so the log cannot miss the start of rendering.
    window->show();

    const int code = QGuiApplication::exec();
    qCInfo(lcStartup, "exiting with code %d", code);
    return code;
}
