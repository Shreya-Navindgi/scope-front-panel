#include "acquisition/SignalPath.h"

#include <QDir>
#include <QElapsedTimer>
#include <QtTest>

#include <cmath>

#include <sys/resource.h>

using namespace scope;

class SignalPathTest : public QObject
{
    Q_OBJECT

    // Thread names as the operating system, and so the monitor, sees them.
    static QMap<QString, int> threads()
    {
        QMap<QString, int> result;
        const QDir tasks("/proc/self/task");
        for (const QString &id : tasks.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            QFile file(tasks.filePath(id + "/comm"));
            if (file.open(QIODevice::ReadOnly))
                result.insert(QString::fromUtf8(file.readAll()).trimmed(), id.toInt());
        }
        return result;
    }

private slots:
    void runsInRealTime()
    {
        SignalPath path;
        GeneratorSettings generator;
        generator.channels[0] = {SignalType::Sine, 6, 2.0f};   // 1 kHz
        generator.channels[1] = {SignalType::Square, 9, 0.5f}; // 10 kHz
        path.setGenerator(generator);
        path.setAcquisition(AcquisitionSettings{}); // 1 ms/div, Auto, 0 V rising
        const float *storage = path.storage(0);
        path.start();
        QTest::qWait(200);

        const auto running = threads();
        QVERIFY2(running.contains("SignalGen"), qPrintable(running.keys().join(',')));
        QVERIFY2(running.contains("Acquisition"), qPrintable(running.keys().join(',')));
        QCOMPARE(getpriority(PRIO_PROCESS, id_t(running["Acquisition"])), 5);
        QCOMPARE(getpriority(PRIO_PROCESS, id_t(running["SignalGen"])), 0);

        QElapsedTimer timer;
        timer.start();
        const std::uint32_t blocksBefore = path.elapsedBlocks();
        const std::uint32_t acquisitionsBefore = path.acquisitions();
        QTest::qWait(1500);
        const double samples = double(path.elapsedBlocks() - blocksBefore) * kBlockSize;
        const double seconds = double(timer.nsecsElapsed()) * 1e-9;
        const double acquisitions = path.acquisitions() - acquisitionsBefore;

        qInfo("%.0f samples/s, %.1f acquisitions/s, %u dropped blocks", samples / seconds,
              acquisitions / seconds, path.droppedBlocks());
        // 50 ms of scheduling delay over 1.5 s.
        QVERIFY(std::abs(samples / seconds / kSampleRate - 1.0) < 0.035);
        QVERIFY(acquisitions / seconds > 30.0);
        QCOMPARE(path.droppedBlocks(), 0u);

        QVERIFY(path.frames().update());
        const DisplayFrame &frame = path.frames().value();
        QCOMPARE(frame.recordLength, 10'000u);
        QCOMPARE(frame.pointCount, kMaxPoints);
        QVERIFY(frame.columnPairs && frame.triggered);

        QVERIFY(path.measurements().update());
        const auto &m = path.measurements().value().channels;
        QVERIFY(m[0].valid && m[1].valid);
        QVERIFY(std::abs(m[0].vpp / 4.0f - 1) < 0.01f);
        QVERIFY(std::abs(m[0].vrms / std::sqrt(2.0f) - 1) < 0.01f);
        QVERIFY(std::abs(m[0].frequency / 1e3f - 1) < 0.01f);
        QVERIFY(std::abs(m[1].vpp / 1.0f - 1) < 0.01f);
        QVERIFY(std::abs(m[1].vrms / 0.5f - 1) < 0.01f);
        QVERIFY(std::abs(m[1].frequency / 1e4f - 1) < 0.01f);

        path.stop();
        QVERIFY(path.storage(0) == storage);
        QVERIFY(!threads().contains("SignalGen"));
        QVERIFY(!threads().contains("Acquisition"));
    }

    void stopsFromEveryState_data()
    {
        QTest::addColumn<AcquisitionState>("state");
        QTest::newRow("Stopped") << AcquisitionState::Stopped;
        QTest::newRow("Armed") << AcquisitionState::Armed;
        QTest::newRow("Triggered") << AcquisitionState::Triggered;
        QTest::newRow("Auto") << AcquisitionState::Auto;
    }
    void stopsFromEveryState()
    {
        QFETCH(AcquisitionState, state);
        AcquisitionSettings settings;
        settings.running = state != AcquisitionState::Stopped;
        settings.mode = state == AcquisitionState::Armed ? TriggerMode::Normal : TriggerMode::Auto;
        if (state == AcquisitionState::Triggered)
            settings.timebaseIndex = kPresetCount - 1;
        else
            settings.triggerLevel = 50.0f; // never reached

        SignalPath path;
        path.setAcquisition(settings);
        path.start();
        QTRY_COMPARE_WITH_TIMEOUT(path.state(), state, 2000);
        QElapsedTimer timer;
        timer.start();
        path.stop();
        QVERIFY(timer.elapsed() < 500);
    }

    void neverStarted()
    {
        SignalPath path;
        path.stop();
    }
};

QTEST_GUILESS_MAIN(SignalPathTest)
#include "tst_signalpath.moc"
