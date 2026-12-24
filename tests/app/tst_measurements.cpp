#include "processing/Measurements.h"

#include <QtTest>

#include <cmath>
#include <vector>

using namespace scope;

class MeasurementsTest : public QObject
{
    Q_OBJECT

    enum Shape { Sine, Square };

    // Exact samples, independent of SignalGenerator.
    static std::vector<float> signal(Shape shape, double amplitude, std::uint32_t period,
                                     std::uint32_t phase, std::uint32_t length)
    {
        std::vector<float> table(period);
        for (std::uint32_t n = 0; n < period; ++n) {
            table[n] = shape == Sine ? float(amplitude * std::cos(2 * M_PI * n / period))
                                     : float(n < period / 2 ? amplitude : -amplitude);
        }
        std::vector<float> samples(length);
        for (std::uint32_t i = 0; i < length; ++i)
            samples[i] = table[(i + phase) % period];
        return samples;
    }
    static ChannelMeasurement measureAll(const std::vector<float> &v)
    {
        return measure({v.data(), v.size(), nullptr, 0});
    }
    static bool close(float value, double exact) { return std::abs(value / exact - 1.0) <= 0.01; }

    static bool accurate(const ChannelMeasurement &m, Shape shape, double amplitude, std::uint32_t period)
    {
        return m.valid && close(m.vpp, 2 * amplitude)
            && close(m.vrms, shape == Sine ? amplitude / std::sqrt(2.0) : amplitude)
            && close(m.frequency, double(kSampleRate) / period);
    }

private slots:
    void everyPresetAndTimebase_data()
    {
        QTest::addColumn<int>("timebase");
        for (std::size_t i = 0; i < kPresetCount; ++i)
            QTest::addRow("%u us/div", kTimebaseMicroseconds[i]) << int(i);
    }
    void everyPresetAndTimebase()
    {
        QFETCH(int, timebase);
        const std::uint32_t length = recordLength(timebase);
        for (std::size_t f = 0; f < kPresetCount; ++f) {
            const std::uint32_t period = periodSamples(f);
            for (Shape shape : {Sine, Square}) {
                for (std::uint32_t phase : {0u, period / 3, period / 2, period - 1}) {
                    const auto m = measureAll(signal(shape, 2.5, period, phase, length));
                    const QString where = QString("%1 Hz, shape %2, phase %3: valid %4, %5 V, %6 V, %7 Hz")
                        .arg(kFrequencyHz[f]).arg(shape).arg(phase).arg(m.valid)
                        .arg(m.vpp).arg(m.vrms).arg(m.frequency);
                    if (length >= 2 * period)
                        QVERIFY2(accurate(m, shape, 2.5, period), qPrintable(where));
                    else
                        QVERIFY2(!m.valid, qPrintable(where));
                }
            }
        }
    }

    void exactlyTwoPeriods_data()
    {
        QTest::addColumn<quint32>("period");
        for (quint32 period : {50u, 100u, 500u, 1000u})
            QTest::addRow("%u samples", period) << period;
    }
    void exactlyTwoPeriods()
    {
        QFETCH(quint32, period);
        for (Shape shape : {Sine, Square}) {
            for (std::uint32_t phase = 0; phase < period; ++phase) {
                const auto m = measureAll(signal(shape, 1.0, period, phase, 2 * period));
                QVERIFY2(accurate(m, shape, 1.0, period),
                         qPrintable(QString("shape %1, phase %2").arg(shape).arg(phase)));
            }
        }
    }

    void amplitudeRange_data()
    {
        QTest::addColumn<double>("amplitude");
        QTest::newRow("10 mV") << 0.01;
        QTest::newRow("10 V") << 10.0;
    }
    void amplitudeRange()
    {
        QFETCH(double, amplitude);
        for (Shape shape : {Sine, Square})
            QVERIFY(accurate(measureAll(signal(shape, amplitude, 1000, 123, 10'000)), shape, amplitude, 1000));
    }

    void notValid()
    {
        QVERIFY(!measure({}).valid);
        QVERIFY(!measureAll({1.0f}).valid);
        QVERIFY(!measureAll(std::vector<float>(10'000, 0.1f)).valid); // constant
        QVERIFY(!measureAll(signal(Sine, 1.0, 1000, 0, 1999)).valid
                || accurate(measureAll(signal(Sine, 1.0, 1000, 0, 1999)), Sine, 1.0, 1000));
        QVERIFY(!measureAll(signal(Sine, 1.0, 1000, 0, 1900)).valid);
        QVERIFY(!measureAll(signal(Square, 1.0, 1000, 0, 1900)).valid);
    }

    void splitRecord()
    {
        const auto samples = signal(Sine, 1.0, 1000, 77, 10'000);
        const auto expected = measureAll(samples);
        for (std::size_t split : {1, 4096, 9999}) {
            const std::vector<float> a(samples.begin(), samples.begin() + split);
            const std::vector<float> b(samples.begin() + split, samples.end());
            const auto m = measure({a.data(), a.size(), b.data(), b.size()});
            QVERIFY(m.valid);
            QCOMPARE(m.vpp, expected.vpp);
            QCOMPARE(m.vrms, expected.vrms);
            QCOMPARE(m.frequency, expected.frequency);
        }
    }

    void frequencySurvivesGlitch()
    {
        auto samples = signal(Sine, 1.0, 1000, 0, 10'000);
        samples[5000] = 3.0f;
        const auto m = measureAll(samples);
        QVERIFY(m.valid);
        QVERIFY(close(m.frequency, 1000.0));
        QVERIFY(close(m.vpp, 4.0)); // the spike is part of the record
    }
};

QTEST_GUILESS_MAIN(MeasurementsTest)
#include "tst_measurements.moc"
