#include "common/StageTimer.h"

#include <QtTest>

#include <thread>

using scope::StageTimer;
using namespace std::chrono_literals;

class StageTimerTest : public QObject
{
    Q_OBJECT

private slots:
    void summary()
    {
        StageTimer timer;
        timer.add(10us);
        timer.add(20us);
        timer.add(60us);
        const auto s = timer.take();
        QCOMPARE(s.count, 3u);
        QCOMPARE(s.averageUs, 30.0);
        QCOMPARE(s.maximumUs, 60.0);

        const auto empty = timer.take(); // starts over
        QCOMPARE(empty.count, 0u);
        QCOMPARE(empty.averageUs, 0.0);
        QCOMPARE(empty.maximumUs, 0.0);
    }

    void twoThreads()
    {
        constexpr std::uint32_t kCount = 200'000;
        StageTimer timer;
        std::atomic<bool> done{false};
        std::thread worker([&] {
            for (std::uint32_t i = 1; i <= kCount; ++i)
                timer.add(std::chrono::microseconds(i % 100 + 1));
            done = true;
        });
        std::uint32_t count = 0;
        double maximum = 0.0;
        const auto collect = [&] {
            const auto s = timer.take();
            count += s.count;
            maximum = std::max(maximum, s.maximumUs);
        };
        while (!done)
            collect();
        worker.join();
        collect();
        QCOMPARE(count, kCount); // none lost, none counted twice
        QCOMPARE(maximum, 100.0);
    }
};

QTEST_GUILESS_MAIN(StageTimerTest)
#include "tst_stagetimer.moc"
