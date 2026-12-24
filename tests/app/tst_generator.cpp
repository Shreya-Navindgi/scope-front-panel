#include "acquisition/SignalGenerator.h"

#include <QtTest>

#include <algorithm>
#include <cmath>

using namespace scope;

class GeneratorTest : public QObject
{
    Q_OBJECT

    using Samples = std::array<std::vector<float>, kChannels>;

    static Samples generate(SignalGenerator &generator, std::size_t atLeast)
    {
        Samples samples;
        const std::size_t blocks = (atLeast + kBlockSize - 1) / kBlockSize;
        for (auto &channel : samples)
            channel.resize(blocks * kBlockSize);
        for (std::size_t b = 0; b < blocks; ++b)
            generator.generateBlock({&samples[0][b * kBlockSize], &samples[1][b * kBlockSize]});
        return samples;
    }

private slots:
    void cleanSignals_data()
    {
        QTest::addColumn<int>("preset");
        for (std::size_t i = 0; i < kPresetCount; ++i)
            QTest::addRow("%u Hz", kFrequencyHz[i]) << int(i);
    }
    void cleanSignals()
    {
        QFETCH(int, preset);
        const std::uint32_t period = periodSamples(preset);
        const float amplitude = 0.7f;
        GeneratorSettings settings;
        settings.channels[0] = {SignalType::Sine, std::uint8_t(preset), amplitude};
        settings.channels[1] = {SignalType::Square, std::uint8_t(preset), amplitude};
        SignalGenerator generator;
        generator.apply(settings);
        const Samples s = generate(generator, 2'000'000);

        // Exact peaks in the first period.
        QCOMPARE(s[0][0], amplitude);
        QCOMPARE(s[0][period / 2], -amplitude);
        QCOMPARE(s[1][0], amplitude);
        QCOMPARE(s[1][period / 2 - 1], amplitude);
        QCOMPARE(s[1][period / 2], -amplitude);
        QCOMPARE(s[1][period - 1], -amplitude);

        double worst = 0.0;
        for (std::uint32_t n = 0; n < period; ++n)
            worst = std::max(worst, std::abs(s[0][n] - amplitude * std::cos(2 * M_PI * n / period)));
        QVERIFY2(worst < 1e-6, qPrintable(QString::number(worst)));

        // Every later period is identical, so there is no drift.
        bool identical = true;
        for (std::size_t n = period; n < s[0].size(); ++n)
            identical = identical && s[0][n] == s[0][n - period] && s[1][n] == s[1][n - period];
        QVERIFY(identical);
    }

    void noise()
    {
        GeneratorSettings settings;
        settings.channels[0] = {SignalType::Sine, 6, 2.0f};
        settings.channels[1] = {SignalType::NoisySine, 6, 2.0f};
        SignalGenerator generator;
        generator.apply(settings);
        const Samples s = generate(generator, 1'000'000);
        const double n = double(s[0].size());
        double sum = 0.0;
        double squares = 0.0;
        double within = 0.0;
        for (std::size_t i = 0; i < s[0].size(); ++i) {
            const double noise = s[1][i] - s[0][i];
            sum += noise;
            squares += noise * noise;
            within += std::abs(noise) < 0.1; // one deviation
        }
        QVERIFY(std::abs(sum / n) < 0.002);
        QVERIFY(std::abs(std::sqrt(squares / n) - 0.1) < 0.002); // 5% of 2 V
        QVERIFY(std::abs(within / n - 0.6827) < 0.01);           // as for a Gaussian
    }

    void amplitudeLimits()
    {
        GeneratorSettings settings;
        settings.channels[0].amplitude = 0.0f;
        settings.channels[1].amplitude = 99.0f;
        SignalGenerator generator;
        generator.apply(settings);
        const Samples s = generate(generator, kBlockSize);
        QCOMPARE(s[0][0], 0.01f);
        QCOMPARE(s[1][0], 10.0f);
    }

    void frequencyChangeRestartsPeriod()
    {
        GeneratorSettings settings;
        settings.channels[0] = {SignalType::Sine, 5, 1.0f};
        settings.channels[1] = {SignalType::Sine, 5, 1.0f};
        SignalGenerator generator;
        generator.apply(settings);
        const Samples before = generate(generator, kBlockSize);
        settings.channels[0].frequencyIndex = 7;
        generator.apply(settings);
        const Samples after = generate(generator, kBlockSize);
        QCOMPARE(after[0][0], 1.0f);
        QCOMPARE(after[0][periodSamples(7) / 2], -1.0f);
        // The other channel carries on: 4096 samples into a 2000-sample period.
        QCOMPARE(after[1][0], before[1][kBlockSize % periodSamples(5)]);
    }

    void glitch_data()
    {
        QTest::addColumn<bool>("enabled");
        QTest::newRow("off by default") << GeneratorSettings{}.glitch;
        QTest::newRow("on") << true;
    }
    void glitch()
    {
        QFETCH(bool, enabled);
        GeneratorSettings settings;
        settings.glitch = enabled;
        SignalGenerator generator;
        generator.apply(settings);
        const Samples s = generate(generator, 3'000'000);
        std::vector<std::size_t> spikes;
        for (std::size_t i = 0; i < 3'000'000; ++i) {
            if (std::abs(s[0][i]) > 1.0f) {
                QCOMPARE(s[0][i], 3.0f);
                spikes.push_back(i);
            }
            QVERIFY(std::abs(s[1][i]) <= 1.0f);
        }
        if (!enabled) {
            QVERIFY(spikes.empty());
            return;
        }
        QCOMPARE(spikes.size(), std::size_t(3));
        QCOMPARE(spikes[1] - spikes[0], std::size_t(1'000'000));
        QCOMPARE(spikes[2] - spikes[1], std::size_t(1'000'000));
    }

    void skippedBlocksKeepTiming()
    {
        SignalGenerator a;
        SignalGenerator b;
        GeneratorSettings settings;
        settings.glitch = true;
        a.apply(settings);
        b.apply(settings);
        generate(a, 100 * kBlockSize);
        for (int i = 0; i < 100; ++i)
            b.skipBlock();
        QVERIFY(generate(a, 200'000) == generate(b, 200'000));
    }
};

QTEST_GUILESS_MAIN(GeneratorTest)
#include "tst_generator.moc"
