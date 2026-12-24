#include "common/Logger.h"

#include "common/Log.h"
#include "common/NonBlockingWriter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>

#include <cerrno>
#include <cstring>
#include <memory>

#include <fcntl.h>
#include <pthread.h>
#include <unistd.h>

namespace scope {

Q_LOGGING_CATEGORY(lcStartup, "scope.startup", QtInfoMsg)
Q_LOGGING_CATEGORY(lcSignal, "scope.signal", QtInfoMsg)
Q_LOGGING_CATEGORY(lcSettings, "scope.settings", QtInfoMsg)
Q_LOGGING_CATEGORY(lcSoak, "scope.soak", QtInfoMsg)
Q_LOGGING_CATEGORY(lcLeak, "scope.leak", QtInfoMsg)
Q_LOGGING_CATEGORY(lcStats, "scope.stats", QtInfoMsg)
Q_LOGGING_CATEGORY(lcPerformance, "scope.performance", QtInfoMsg)
Q_LOGGING_CATEGORY(lcMemory, "scope.memory", QtInfoMsg)

namespace {

struct LogState {
    QMutex mutex;
    int file = -1;
    std::unique_ptr<NonBlockingWriter> terminal;
    QtMessageHandler previousHandler = nullptr;
    bool active = false;
};

// Never destroyed, because messages can arrive until the very end.
LogState &state()
{
    static LogState &instance = *new LogState;
    return instance;
}

const char *levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg: return "DEBUG";
    case QtInfoMsg: return "INFO ";
    case QtWarningMsg: return "WARN ";
    case QtCriticalMsg: return "ERROR";
    case QtFatalMsg: return "FATAL";
    }
    return "?    ";
}

bool writeAll(int file, const QByteArray &data)
{
    qsizetype done = 0;
    while (done < data.size()) {
        const ssize_t n = ::write(file, data.constData() + done, std::size_t(data.size() - done));
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return false;
        done += n;
    }
    return true;
}

void handleMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    // The operating system's name, as in the monitor's per-thread CPU figures.
    char thread[16] = "?";
    pthread_getname_np(pthread_self(), thread, sizeof thread);

    const QByteArray level = levelName(type);
    const QByteArray category = context.category ? context.category : "default";
    const QByteArray text = QString(message).replace('\n', " | ").toUtf8();

    LogState &log = state();
    const QMutexLocker lock(&log.mutex);
    if (log.file >= 0) {
        // One write per line, so a crash loses nothing already logged.
        const QByteArray line = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toLatin1()
            + ' ' + level + ' ' + category + " [" + thread + "] " + text + '\n';
        if (!writeAll(log.file, line)) {
            log.terminal->write("scope-panel: the log file cannot be written any more\n");
            ::close(log.file);
            log.file = -1;
        }
    }
    if (type != QtDebugMsg && type != QtInfoMsg)
        log.terminal->write("scope-panel: " + level.trimmed() + ' ' + category + ": " + text + '\n');
}

} // namespace

bool startLogging(const QString &path, QString *error)
{
    stopLogging();

    const QFileInfo info(path);
    if (info.isFile()) {
        const QString previous = path + ".previous";
        QFile::remove(previous);
        QFile::rename(path, previous);
    }
    QDir().mkpath(info.absolutePath());
    const int file = ::open(QFile::encodeName(path).constData(),
                            O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (file < 0 && error)
        *error = QString("cannot open log file %1: %2").arg(path, QString::fromLocal8Bit(std::strerror(errno)));

    LogState &log = state();
    const QMutexLocker lock(&log.mutex);
    log.file = file;
    log.terminal = std::make_unique<NonBlockingWriter>(STDERR_FILENO);
    log.previousHandler = qInstallMessageHandler(handleMessage);
    log.active = true;
    return file >= 0;
}

void stopLogging()
{
    LogState &log = state();
    const QMutexLocker lock(&log.mutex);
    if (!log.active)
        return;
    qInstallMessageHandler(log.previousHandler);
    if (log.file >= 0)
        ::close(log.file);
    log.file = -1;
    log.active = false;
}

} // namespace scope
