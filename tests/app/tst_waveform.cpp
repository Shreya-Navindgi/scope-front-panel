#include "view/WaveformGeometry.h"

#include <QtTest>

#include <vector>

using namespace scope;

class WaveformTest : public QObject
{
    Q_OBJECT

    // One extra point shows a write past the end.
    static std::vector<PlotPoint> trace(const DisplayFrame &frame, float voltsPerDiv, int timebase)
    {
        std::vector<PlotPoint> points(kMaxPoints + 1, PlotPoint{-7.0f, -7.0f});
        fillTrace(frame, 0, voltsPerDiv, std::uint8_t(timebase), points.data());
        return points;
    }
    static DisplayFrame frameOf(std::uint32_t count, int timebase, bool pairs)
    {
        DisplayFrame frame;
        frame.pointCount = count;
        frame.timebaseIndex = std::uint8_t(timebase);
        frame.columnPairs = pairs;
        return frame;
    }

private slots:
    void voltageScale()
    {
        QCOMPARE(voltsToY(0.0f, 1.0f), 200.5f);
        QCOMPARE(voltsToY(1.0f, 1.0f), 150.5f); // one division up is 50 px
        QCOMPARE(voltsToY(-4.0f, 1.0f), 400.5f);
        QCOMPARE(voltsToY(1.0f, 2.0f), 175.5f);
        QCOMPARE(voltsToY(0.04f, 0.01f), 0.5f);
    }

    void shortRecordFillsTheWidth()
    {
        DisplayFrame frame = frameOf(100, 0, false);
        frame.points[0][50] = 1.0f; // the trigger sample
        frame.points[0][99] = 2.0f;
        const auto p = trace(frame, 1.0f, 0);
        QCOMPARE(p[0].x, 0.5f);
        QCOMPARE(p[1].x, 8.5f);
        QCOMPARE(p[50].x, 400.5f); // the centre
        QCOMPARE(p[50].y, 150.5f);
        QCOMPARE(p[99].x, 792.5f);
        // The rest repeats the last point.
        for (std::uint32_t i = 100; i < kMaxPoints; ++i)
            QVERIFY(p[i].x == 792.5f && p[i].y == 100.5f);
        QCOMPARE(p[kMaxPoints].x, -7.0f);
    }

    void decimatedRecordHasOneXPerColumn()
    {
        DisplayFrame frame = frameOf(kMaxPoints, 12, true);
        frame.points[0][801] = 3.0f; // spike in column 400
        const auto p = trace(frame, 1.0f, 12);
        for (std::uint32_t i = 0; i < kMaxPoints; ++i)
            QCOMPARE(p[i].x, float(i / 2) + 0.5f);
        QCOMPARE(p[801].y, 50.5f);
        QCOMPARE(p[800].y, 200.5f);
        QCOMPARE(p[kMaxPoints].x, -7.0f);
    }

    void otherTimebaseStretchesAroundTheTrigger()
    {
        const DisplayFrame frame = frameOf(kMaxPoints, 6, true); // 1 ms/div
        const auto half = trace(frame, 1.0f, 7);                 // shown at 2 ms/div
        QCOMPARE(half[0].x, 200.5f);
        QCOMPARE(half[800].x, 400.5f);
        QCOMPARE(half[1200].x, 500.5f);
        const auto tenfold = trace(frame, 1.0f, 3); // shown at 100 us/div
        QCOMPARE(tenfold[800].x, 400.5f);
        QCOMPARE(tenfold[802].x, 410.5f);
    }

    void emptyFrame()
    {
        const auto p = trace(DisplayFrame{}, 1.0f, 0);
        QVERIFY(p[0].x == 400.0f && p[kMaxPoints - 1].x == 400.0f);
        QCOMPARE(p[kMaxPoints].x, -7.0f);
    }
};

QTEST_GUILESS_MAIN(WaveformTest)
#include "tst_waveform.moc"
