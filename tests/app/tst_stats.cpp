#include "common/NonBlockingWriter.h"
#include "common/StatsPublisher.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <csignal>
#include <thread>

#include <fcntl.h>
#include <limits.h>
#include <sys/socket.h>
#include <unistd.h>

using namespace scope;

class StatsTest : public QObject
{
    Q_OBJECT

    // Everything that can be read at once.
    static QByteArray drain(int fd)
    {
        ::fcntl(fd, F_SETFL, O_NONBLOCK);
        QByteArray all;
        char buffer[65536];
        for (ssize_t n; (n = ::read(fd, buffer, sizeof buffer)) > 0;)
            all.append(buffer, n);
        return all;
    }
    static QByteArray numberedLine(int n) { return QByteArray::number(n).rightJustified(199, '.') + '\n'; }

private slots:
    void initTestCase() { std::signal(SIGPIPE, SIG_IGN); }

    void lineFormat()
    {
        StatsSample sample;
        sample.sequence = 7;
        sample.fps = 59.94;
        sample.live = true;
        sample.running = true;
        sample.timebaseSeconds = 0.00001;
        sample.acquisitionsPerSecond = 58.66;
        sample.droppedBlocks = 3;
        sample.renderer = "D3D12 \"quoted\"\n" + QString(5000, 'x');
        const QByteArray line = formatStats(sample);
        QVERIFY(line.endsWith('\n') && line.count('\n') == 1);
        QVERIFY(line.size() < PIPE_BUF);

        const QJsonObject o = QJsonDocument::fromJson(line).object();
        const QStringList keys = o.keys();
        QCOMPARE(QSet<QString>(keys.begin(), keys.end()),
                 (QSet<QString>{"seq", "fps", "live", "state", "timebase_s_div", "acq_per_s",
                                "dropped_blocks", "renderer"}));
        QCOMPARE(o["seq"].toInt(), 7);
        QCOMPARE(o["fps"].toDouble(), 59.9);
        QCOMPARE(o["live"].toBool(), true);
        QCOMPARE(o["state"].toString(), "running");
        QCOMPARE(o["timebase_s_div"].toDouble(), 0.00001);
        QCOMPARE(o["acq_per_s"].toDouble(), 58.7);
        QCOMPARE(o["dropped_blocks"].toInt(), 3);
        QVERIFY(o["renderer"].toString().startsWith("D3D12 \"quoted\"\n"));

        sample.running = false;
        QCOMPARE(QJsonDocument::fromJson(formatStats(sample))["state"].toString(), "stopped");
    }

    void liveFlag()
    {
        SettingsModel settings; // running at 1 ms/div
        LiveTracker live(settings);
        QVERIFY(live.endPeriod());

        settings.setTimebaseIndex(7); // 2 ms/div is still live
        QVERIFY(live.endPeriod());
        settings.setTimebaseIndex(8); // 5 ms/div is not
        QVERIFY(!live.endPeriod());
        QVERIFY(!live.endPeriod());

        settings.setTimebaseIndex(0); // fast again, but not for the whole period
        QVERIFY(!live.endPeriod());
        QVERIFY(live.endPeriod());

        settings.setTimebaseIndex(12); // a short interruption within one period
        settings.setTimebaseIndex(0);
        QVERIFY(!live.endPeriod());
        QVERIFY(live.endPeriod());

        settings.setRunning(false);
        settings.setRunning(true);
        QVERIFY(!live.endPeriod());
        QVERIFY(live.endPeriod());
    }

    void publisher()
    {
        const SettingsModel settings;
        const SignalPath path; // not started
        FrameCounter frames;
        QList<QJsonObject> lines;
        bool deliver = true;
        StatsPublisher stats(settings, path, frames, [&](const QByteArray &line) {
            if (deliver)
                lines << QJsonDocument::fromJson(line).object();
            return deliver;
        });
        stats.setRenderer("test");

        for (int i = 0; i < 30; ++i)
            frames.add();
        QTest::qWait(100);
        stats.publish();
        QCOMPARE(lines[0]["seq"].toInt(), 1);
        const double fps = lines[0]["fps"].toDouble();
        QVERIFY2(fps > 100 && fps <= 301, qPrintable(QString::number(fps))); // 30 in 0.1 s or more
        QVERIFY(!lines[0]["live"].toBool()); // no frame was on screen when it began
        QCOMPARE(lines[0]["renderer"].toString(), "test");

        QTest::qWait(20);
        stats.publish();
        QCOMPARE(lines[1]["fps"].toDouble(), 0.0);
        QVERIFY(lines[1]["live"].toBool());

        // Undelivered lines use up numbers, and are reported once.
        deliver = false;
        QTest::ignoreMessage(QtWarningMsg, "line 3 dropped: the reader is not keeping up");
        for (int i = 0; i < 3; ++i)
            stats.publish();
        deliver = true;
        QTest::ignoreMessage(QtWarningMsg, "delivering again after 3 dropped lines");
        stats.publish();
        QCOMPARE(lines.last()["seq"].toInt(), 6);
    }

    void oneLinePerSecond()
    {
        const SettingsModel settings;
        const SignalPath path;
        const FrameCounter frames;
        int count = 0;
        StatsPublisher stats(settings, path, frames, [&](const QByteArray &) { return ++count > 0; });
        stats.start();
        QTest::qWait(3500);
        QCOMPARE(count, 3);
    }

    void fullPipeDropsWithoutWaiting()
    {
        int ends[2];
        QCOMPARE(::pipe(ends), 0);
        {
            NonBlockingWriter writer(ends[1]);
            QElapsedTimer timer;
            timer.start();
            qint64 slowest = 0;
            int accepted = 0;
            for (int i = 0; i < 2000; ++i) { // 400 KB into a 64 KB pipe
                const qint64 before = timer.nsecsElapsed();
                accepted += writer.write(numberedLine(i));
                slowest = std::max(slowest, timer.nsecsElapsed() - before);
            }
            QVERIFY(accepted > 100 && accepted < 2000);
            QVERIFY2(slowest < 50'000'000, qPrintable(QString::number(slowest)));

            // Only whole lines arrive, and exactly those that were accepted.
            const QList<QByteArray> lines = drain(ends[0]).split('\n');
            QCOMPARE(lines.size(), accepted + 1);
            for (int i = 0; i < accepted; ++i)
                QCOMPARE(lines[i] + '\n', numberedLine(i));

            QVERIFY(writer.write(numberedLine(1))); // flows again
            // The original keeps its mode, which other programs may share.
            QVERIFY(!(::fcntl(ends[1], F_GETFL) & O_NONBLOCK));

            ::close(ends[0]);
            QVERIFY(!writer.write(numberedLine(2))); // the reader is gone
        }
        ::close(ends[1]);
    }

    void fullSocketDropsWithoutWaiting()
    {
        int ends[2];
        QCOMPARE(::socketpair(AF_UNIX, SOCK_STREAM, 0, ends), 0);
        NonBlockingWriter writer(ends[1]);
        int accepted = 0;
        for (int i = 0; i < 20000; ++i)
            accepted += writer.write(numberedLine(i));
        QVERIFY(accepted > 10 && accepted < 20000);
        QByteArray received = drain(ends[0]);
        QVERIFY(writer.write(numberedLine(0))); // completes a line sent in part, if any
        received += drain(ends[0]);
        const QList<QByteArray> lines = received.split('\n');
        QCOMPARE(lines.size(), accepted + 2);
        for (int i = 0; i < accepted; ++i)
            QCOMPARE(lines[i] + '\n', numberedLine(i));
        ::close(ends[0]);
        ::close(ends[1]);
    }

    void fileAlwaysHoldsOneLine()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("stats.json");
        QVERIFY(prepareFile(path));
        QVERIFY(!QFile::exists(path));
        QVERIFY(replaceFile(path, numberedLine(0)));
        std::atomic<bool> done{false};
        std::thread writer([&] {
            for (int i = 1; i <= 3000; ++i)
                replaceFile(path, numberedLine(i));
            done = true;
        });
        int reads = 0;
        int broken = 0;
        while (!done) {
            QFile file(path);
            const QByteArray content = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
            ++reads;
            broken += content.size() != 200 || !content.endsWith('\n');
        }
        writer.join();
        QVERIFY(reads > 100);
        QCOMPARE(broken, 0);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files).size(), 1);
        QVERIFY(!prepareFile("/proc/no/stats.json"));
    }
};

QTEST_GUILESS_MAIN(StatsTest)
#include "tst_stats.moc"
