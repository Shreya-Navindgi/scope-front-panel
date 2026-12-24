#include "processing/Decimator.h"

#include <QtTest>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace scope;

class DecimatorTest : public QObject
{
    Q_OBJECT

    static RecordView whole(const std::vector<float> &v) { return {v.data(), v.size(), nullptr, 0}; }

    static void addTimebases()
    {
        QTest::addColumn<quint32>("length");
        for (std::size_t i = 0; i < kPresetCount; ++i)
            QTest::addRow("%u us/div", kTimebaseMicroseconds[i]) << recordLength(i);
    }

private slots:
    void spikeAlwaysVisible_data() { addTimebases(); }
    void spikeAlwaysVisible()
    {
        QFETCH(quint32, length);
        std::vector<float> samples(length);
        for (std::uint32_t i = 0; i < length; ++i)
            samples[i] = std::sin(float(i % 997) * 0.0063f);

        QList<quint32> positions{0, 1, length / 3, length / 2, length - 2, length - 1};
        for (quint64 column : {1, 2, 399, 400, 798, 799}) {
            const quint32 first = quint32(column * length / kColumns);
            positions << first << (first ? first - 1 : 0);
        }
        std::vector<float> out(kMaxPoints);
        for (quint32 position : positions) {
            for (float spike : {3.0f, -3.0f}) {
                const float original = samples[position];
                samples[position] = spike;
                const std::uint32_t count = decimate(whole(samples), out.data());
                samples[position] = original;

                QCOMPARE(count, std::min(length, kMaxPoints));
                QCOMPARE(std::count(out.begin(), out.begin() + count, spike), 1);
                const quint32 at = quint32(std::find(out.begin(), out.end(), spike) - out.begin());
                if (length <= kMaxPoints) {
                    QCOMPARE(at, position);
                } else {
                    const quint64 column = at / 2;
                    QVERIFY(position >= column * length / kColumns);
                    QVERIFY(position < (column + 1) * length / kColumns);
                }
            }
        }
    }

    void columnBoundaries_data()
    {
        QTest::addColumn<quint32>("length");
        QTest::newRow("shortest with columns") << 1601u;
        QTest::newRow("multiple of 800") << 8000u;
        QTest::newRow("uneven") << 2000u;
        QTest::newRow("prime") << 10'007u;
    }
    void columnBoundaries()
    {
        // On a ramp, each column's minimum is its first sample and its maximum its last.
        QFETCH(quint32, length);
        std::vector<float> ramp(length);
        for (std::uint32_t i = 0; i < length; ++i)
            ramp[i] = float(i);
        std::vector<float> out(kMaxPoints);
        QCOMPARE(decimate(whole(ramp), out.data()), kMaxPoints);
        QCOMPARE(out.front(), 0.0f);
        QCOMPARE(out.back(), float(length - 1));
        for (std::uint32_t c = 1; c < kColumns; ++c) {
            QCOMPARE(out[2 * c], out[2 * c - 1] + 1.0f); // no gap, no overlap
            QCOMPARE(out[2 * c], float(quint64(c) * length / kColumns));
        }
    }

    void keepsOrderOfOccurrence()
    {
        std::vector<float> samples(8000, 0.0f); // 10 per column
        samples[12] = 5.0f;  // column 1: maximum first
        samples[17] = -5.0f;
        samples[22] = -5.0f; // column 2: minimum first
        samples[27] = 5.0f;
        std::vector<float> out(kMaxPoints);
        decimate(whole(samples), out.data());
        QCOMPARE(out[2], 5.0f);
        QCOMPARE(out[3], -5.0f);
        QCOMPARE(out[4], -5.0f);
        QCOMPARE(out[5], 5.0f);
    }

    void shortRecordsAreCopied_data()
    {
        QTest::addColumn<quint32>("length");
        QTest::newRow("100") << 100u;
        QTest::newRow("799") << 799u;
        QTest::newRow("1000") << 1000u;
        QTest::newRow("1600") << 1600u;
    }
    void shortRecordsAreCopied()
    {
        QFETCH(quint32, length);
        std::vector<float> samples(length);
        for (std::uint32_t i = 0; i < length; ++i)
            samples[i] = float(i * 7 % 101);
        std::vector<float> out(kMaxPoints);
        QCOMPARE(decimate(whole(samples), out.data()), length);
        QVERIFY(std::equal(samples.begin(), samples.end(), out.begin()));
    }

    void splitRecords_data() { shortRecordsAreCopied_data(); QTest::newRow("5000") << 5000u; }
    void splitRecords()
    {
        // A record that crosses the end of the ring gives the same result.
        QFETCH(quint32, length);
        std::vector<float> samples(length);
        for (std::uint32_t i = 0; i < length; ++i)
            samples[i] = float((i * 7919) % 1009);
        std::vector<float> expected(kMaxPoints, -1.0f);
        const std::uint32_t count = decimate(whole(samples), expected.data());
        for (std::size_t split : {std::size_t(1), std::size_t(length / 2 + 1), std::size_t(length - 1)}) {
            const std::vector<float> a(samples.begin(), samples.begin() + split);
            const std::vector<float> b(samples.begin() + split, samples.end());
            std::vector<float> out(kMaxPoints, -1.0f);
            QCOMPARE(decimate({a.data(), a.size(), b.data(), b.size()}, out.data()), count);
            QVERIFY(out == expected);
        }
    }
};

QTEST_GUILESS_MAIN(DecimatorTest)
#include "tst_decimator.moc"
