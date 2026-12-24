#include "common/LeakInjector.h"
#include "common/ProcessMemory.h"

#include <QtTest>

using namespace scope;

class LeakTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QLoggingCategory::setFilterRules("scope.leak.info=false"); }

    void rate_data()
    {
        QTest::addColumn<int>("rate");
        QTest::newRow("1 KB/min") << 1;
        QTest::newRow("50 KB/min") << 50;
        QTest::newRow("333 KB/min") << 333;
    }
    void rate()
    {
        QFETCH(int, rate);
        LeakInjector leak(rate);
        for (qint64 second = 1; second <= 3600; ++second) {
            leak.advanceTo(second * 1000);
            const qint64 due = qint64(rate) * 1024 * second / 60;
            // Whole pages, so up to one page behind and never ahead.
            QVERIFY(leak.leakedBytes() <= due && leak.leakedBytes() > due - 4096);
        }
    }

    void lateTimerCatchesUp()
    {
        LeakInjector leak(50);
        leak.advanceTo(1000);
        leak.advanceTo(600'000); // nothing happened for ten minutes
        QCOMPARE(leak.leakedBytes(), 500 * 1024);
        leak.advanceTo(600'000);
        QCOMPARE(leak.leakedBytes(), 500 * 1024);
    }

    void growthIsVisibleOutside()
    {
        LeakInjector leak(1024);
        leak.advanceTo(1000);
        const auto before = readProcessMemory();
        const qint64 leakedBefore = leak.leakedBytes();
        for (int second = 2; second <= 480; ++second)
            leak.advanceTo(second * 1000);
        const auto after = readProcessMemory();
        QVERIFY(before && after);
        const qint64 leaked = (leak.leakedBytes() - leakedBefore) / 1024;
        // The written part, because tests that start or end meanwhile move the pages of
        // shared libraries in and out of USS.
        const qint64 grown = after->privateDirtyKb - before->privateDirtyKb;
        QVERIFY2(std::abs(grown - leaked) < 200,
                 qPrintable(QString("leaked %1 KB, grew %2 KB").arg(leaked).arg(grown)));
    }

    void timerDrivesIt()
    {
        LeakInjector leak(6000); // 100 KB per second
        leak.start();
        QTest::qWait(2500);
        // Two ticks, each up to 5% early (Qt's coarse timers), less one page.
        QCOMPARE_GE(leak.leakedBytes(), 186 * 1024);
        QCOMPARE_LE(leak.leakedBytes(), 260 * 1024);
    }
};

QTEST_GUILESS_MAIN(LeakTest)
#include "tst_leak.moc"
