#include "common/Log.h"
#include "common/Logger.h"
#include "common/ProcessMemory.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QThread>
#include <QtTest>

using namespace scope;

class LoggerTest : public QObject
{
    Q_OBJECT

    static QStringList lines(const QString &path)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts);
    }

private slots:
    void cleanup() { stopLogging(); }

    void lineFormat()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("new/folder/a.log");
        QVERIFY(startLogging(path, nullptr));
        qCInfo(lcSoak, "first");
        qCDebug(lcSoak, "not shown");
        qCWarning(lcSignal, "two\nlines");
        QThread *worker = QThread::create([] { qCInfo(lcSignal, "from a worker"); });
        worker->setObjectName("Acquisition");
        worker->start();
        QVERIFY(worker->wait());
        delete worker;
        stopLogging();

        const QStringList log = lines(path);
        QCOMPARE(log.size(), 3);
        const QString time = R"(^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}Z )";
        QVERIFY2(log[0].contains(QRegularExpression(time + R"(INFO  scope\.soak \[tst_logger\] first$)")),
                 qPrintable(log[0]));
        QVERIFY2(log[1].contains(QRegularExpression(time + R"(WARN  scope\.signal \[tst_logger\] two \| lines$)")),
                 qPrintable(log[1]));
        QVERIFY2(log[2].contains("[Acquisition] from a worker"), qPrintable(log[2]));
    }

    void previousLogIsKept()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("a.log");
        for (const char *run : {"one", "two", "three"}) {
            QVERIFY(startLogging(path, nullptr));
            qCInfo(lcStartup, "%s", run);
            stopLogging();
        }
        QCOMPARE(lines(path).size(), 1);
        QVERIFY(lines(path).constFirst().endsWith("three"));
        QVERIFY(lines(path + ".previous").constFirst().endsWith("two"));
    }

    void unusablePath()
    {
        QString error;
        QVERIFY(!startLogging("/proc/no/such.log", &error));
        QVERIFY2(error.contains("/proc/no/such.log"), qPrintable(error));
        qCInfo(lcStartup, "logging without a file is harmless");
    }

    void qmlWarnings()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("a.log");
        QVERIFY(startLogging(path, nullptr));
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nQtObject { property int n: missing.value }",
                          QUrl("qrc:/Broken.qml"));
        delete component.create();
        stopLogging();
        const QString log = lines(path).join('\n');
        QVERIFY2(log.contains("WARN ") && log.contains("Broken.qml:2") && log.contains("missing"),
                 qPrintable(log));
    }

    void processMemory()
    {
        const auto parsed = parseSmapsRollup("5f-7f ---p 00000000 00:00 0  [rollup]\n"
                                             "Rss:              225300 kB\n"
                                             "Pss:              194742 kB\n"
                                             "Private_Clean:     87900 kB\n"
                                             "Private_Dirty:     81140 kB\n");
        QVERIFY(parsed);
        QCOMPARE(parsed->rssKb, 225300);
        QCOMPARE(parsed->ussKb, 169040);
        QCOMPARE(parsed->privateDirtyKb, 81140);
        QVERIFY(!parseSmapsRollup("nonsense"));
        const auto own = readProcessMemory();
        QVERIFY(own && own->ussKb > 0 && own->rssKb >= own->ussKb);
    }
};

QTEST_GUILESS_MAIN(LoggerTest)
#include "tst_logger.moc"
