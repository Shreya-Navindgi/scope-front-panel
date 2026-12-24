#include "acquisition/EdgeTrigger.h"

#include <QtTest>

using namespace scope;

class TriggerTest : public QObject
{
    Q_OBJECT

    static QList<int> fires(EdgeTrigger &trigger, const QList<float> &samples)
    {
        QList<int> result;
        for (int i = 0; i < samples.size(); ++i) {
            if (trigger.feed(samples[i]))
                result << i;
        }
        return result;
    }

private slots:
    void edges_data()
    {
        QTest::addColumn<TriggerEdge>("edge");
        QTest::addColumn<QList<float>>("samples");
        QTest::addColumn<QList<int>>("expected");
        using F = QList<float>;
        using I = QList<int>;
        const auto rising = TriggerEdge::Rising;
        const auto falling = TriggerEdge::Falling;
        // Level 0.5, hysteresis 0.1.
        QTest::newRow("rising, past the level") << rising << F{0, 0.4f, 0.6f, 1, 0, 1} << I{2, 5};
        QTest::newRow("rising, exactly at the level") << rising << F{0, 0.5f, 1} << I{1};
        QTest::newRow("rising, just below") << rising << F{0, 0.499f, 0.499f} << I{};
        QTest::newRow("falling, past the level") << falling << F{1, 0.6f, 0.4f, 0, 1, 0} << I{2, 5};
        QTest::newRow("falling, exactly at the level") << falling << F{1, 0.5f, 0} << I{1};
        QTest::newRow("falling, just above") << falling << F{1, 0.501f, 0.501f} << I{};
        QTest::newRow("starts above, no edge yet") << rising << F{1, 1, 1} << I{};
        QTest::newRow("noise at the level") << rising
            << F{0, 0.52f, 0.45f, 0.55f, 0.41f, 0.51f, 0.48f, 0.5f} << I{1};
        QTest::newRow("beyond the hysteresis") << rising << F{0, 0.6f, 0.39f, 0.5f} << I{1, 3};
        QTest::newRow("falling noise") << falling << F{1, 0.48f, 0.55f, 0.45f, 0.61f, 0.5f} << I{1, 5};
        QTest::newRow("single-sample spike") << rising << F{0.3f, 0.3f, 3, 0.3f, 0.3f, 3, 0.3f} << I{2, 5};
    }
    void edges()
    {
        QFETCH(TriggerEdge, edge);
        QFETCH(QList<float>, samples);
        QFETCH(QList<int>, expected);
        EdgeTrigger trigger;
        trigger.configure(0.5f, 0.1f, edge);
        QCOMPARE(fires(trigger, samples), expected);
    }

    void resetForgetsHistory()
    {
        EdgeTrigger trigger;
        trigger.configure(0.5f, 0.1f, TriggerEdge::Rising);
        QVERIFY(!trigger.feed(0.0f));
        trigger.reset();
        QVERIFY(!trigger.feed(1.0f));
    }
};

QTEST_GUILESS_MAIN(TriggerTest)
#include "tst_trigger.moc"
