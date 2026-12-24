#include "view/FrontPanel.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QScreen>
#include <QThread>

namespace {

Q_LOGGING_CATEGORY(lcStartup, "scope.startup")

void logPlatform()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const QSize size = screen ? screen->size() : QSize();
    qCInfo(lcStartup).noquote() << "Qt" << qVersion() << "| platform plugin:"
                                << QGuiApplication::platformName();
    qCInfo(lcStartup, "screen: %dx%d, scale %.2f, %.1f Hz", size.width(), size.height(),
           screen ? screen->devicePixelRatio() : 0.0, screen ? screen->refreshRate() : 0.0);
}

// Must run on the thread that renders, where the OpenGL context is current.
void logRendering(QQuickWindow *window)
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
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL); // the target has OpenGL ES 2.0

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("scope-panel");
    QGuiApplication::setApplicationVersion(SCOPE_VERSION);

    QCommandLineParser parser;
    parser.setApplicationDescription("Front panel of a simulated 2-channel oscilloscope.");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption glitch(
        "glitch", "Add a one-sample spike of 3 x the amplitude to channel 1 once per second.");
    parser.addOption(glitch);
    parser.process(app);

    logPlatform();

    // Declared before the engine, so the window is gone before the data it draws.
    scope::FrontPanel panel(parser.isSet(glitch));
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"panel", QVariant::fromValue(&panel)}});
    engine.loadFromModule("ScopePanel", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!window)
        return 1;

    QObject::connect(window, &QQuickWindow::sceneGraphInitialized, window,
                     [window] { logRendering(window); }, Qt::DirectConnection);
    panel.setWindow(window);
    panel.start();
    // Shown only now, so the log cannot miss the start of rendering.
    window->show();
    return QGuiApplication::exec();
}
