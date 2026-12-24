#include "common/LatestValue.h"

#include <QtTest>

#include <thread>

using scope::LatestValue;

class LatestValueTest : public QObject
{
    Q_OBJECT

private slots:
    void initialValue()
    {
        LatestValue<int> latest(7);
        QVERIFY(!latest.update());
        QCOMPARE(latest.value(), 7);
    }

    void newestWins()
    {
        LatestValue<int> latest;
        latest.write(1);
        latest.write(2);
        QVERIFY(latest.hasNew());
        latest.write(3);
        QVERIFY(latest.hasNew());
        QVERIFY(latest.update());
        QVERIFY(!latest.hasNew());
        QCOMPARE(latest.value(), 3);
        QVERIFY(!latest.update()); // nothing newer
        QCOMPARE(latest.value(), 3);
        latest.write(4);
        QCOMPARE(latest.value(), 3); // unchanged until the reader asks
        QVERIFY(latest.update());
        QCOMPARE(latest.value(), 4);
    }

    void twoThreads()
    {
        // Every element of a value is the same number, so a mix of two values shows.
        using Value = std::array<std::uint32_t, 256>;
        constexpr std::uint32_t kLast = 200'000;
        LatestValue<Value> latest;

        std::thread writer([&latest] {
            for (std::uint32_t n = 1; n <= kLast; ++n) {
                latest.slot().fill(n);
                latest.publish();
            }
        });
        bool intact = true;
        std::uint32_t previous = 0;
        while (previous < kLast) {
            if (!latest.update())
                continue;
            const Value &value = latest.value();
            for (std::uint32_t element : value)
                intact = intact && element == value[0];
            intact = intact && value[0] > previous;
            previous = value[0];
        }
        writer.join();
        QVERIFY(intact);
    }
};

QTEST_GUILESS_MAIN(LatestValueTest)
#include "tst_latestvalue.moc"
