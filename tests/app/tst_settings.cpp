#include "control/Format.h"
#include "control/SettingsLog.h"
#include "control/SettingsModel.h"

#include <QSignalSpy>
#include <QtTest>

#include <cmath>
#include <limits>

using namespace scope;

class SettingsTest : public QObject
{
    Q_OBJECT

    // Steps from the bottom of a table to the top and back, one at a time.
    template <typename Step, typename Text>
    static void walk(Step step, Text text, const QStringList &expected)
    {
        step(-100);
        QStringList up{text()};
        for (int i = 1; i < expected.size(); ++i) {
            step(1);
            up << text();
        }
        QCOMPARE(up, expected);
        step(1);
        QCOMPARE(text(), expected.last());

        for (int i = int(expected.size()) - 2; i >= 0; --i) {
            step(-1);
            QCOMPARE(text(), expected[i]);
        }
        step(-1);
        QCOMPARE(text(), expected.first());
    }

private slots:
    void timebaseSteps()
    {
        SettingsModel model;
        QCOMPARE(model.timebaseText(), "1 ms/div");
        walk([&](int n) { model.stepTimebase(n); }, [&] { return model.timebaseText(); },
             {"10 µs/div", "20 µs/div", "50 µs/div", "100 µs/div", "200 µs/div", "500 µs/div",
              "1 ms/div", "2 ms/div", "5 ms/div", "10 ms/div", "20 ms/div", "50 ms/div",
              "100 ms/div"});
        QCOMPARE(model.acquisitionSettings().timebaseIndex, std::uint8_t(0));
    }

    void channelSteps()
    {
        SettingsModel model;
        for (ChannelSettings *channel : {model.channel1(), model.channel2()}) {
            walk([&](int n) { channel->stepVoltsPerDiv(n); },
                 [&] { return channel->voltsPerDivText(); },
                 {"10 mV/div", "20 mV/div", "50 mV/div", "100 mV/div", "200 mV/div", "500 mV/div",
                  "1 V/div", "2 V/div", "5 V/div"});
            walk([&](int n) { channel->stepFrequency(n); }, [&] { return channel->frequencyText(); },
                 {"10 Hz", "20 Hz", "50 Hz", "100 Hz", "200 Hz", "500 Hz", "1 kHz", "2 kHz",
                  "5 kHz", "10 kHz", "20 kHz", "50 kHz", "100 kHz"});
            walk([&](int n) { channel->stepAmplitude(n); }, [&] { return channel->amplitudeText(); },
                 {"10 mV", "20 mV", "50 mV", "100 mV", "200 mV", "500 mV", "1 V", "2 V", "5 V",
                  "10 V"});
        }
    }

    void hugeStepsStopAtTheEnds()
    {
        SettingsModel model;
        model.stepTimebase(std::numeric_limits<int>::max());
        QCOMPARE(model.timebaseIndex(), int(kPresetCount) - 1);
        model.stepTimebase(std::numeric_limits<int>::min());
        QCOMPARE(model.timebaseIndex(), 0);
    }

    void stepAtLimitReportsNothing()
    {
        SettingsModel model;
        model.stepTimebase(100);
        QSignalSpy changed(&model, &SettingsModel::changed);
        QSignalSpy timebase(&model, &SettingsModel::timebaseChanged);
        const int revision = model.revision();
        model.stepTimebase(1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(timebase.count(), 0);
        QCOMPARE(model.revision(), revision);
    }

    void triggerLevelSteps()
    {
        SettingsModel model; // channel 1 at 1 V/div
        for (int i = 0; i < 7; ++i)
            model.stepTriggerLevel(1);
        QCOMPARE(model.triggerLevel(), 0.7);
        QCOMPARE(model.triggerLevelText(), "700 mV");

        // Across the whole range and back to exactly zero.
        for (int i = 0; i < 100; ++i)
            model.stepTriggerLevel(1);
        QCOMPARE(model.triggerLevel(), 4.0);
        for (int i = 0; i < 100; ++i)
            model.stepTriggerLevel(-1);
        QCOMPARE(model.triggerLevel(), -4.0);
        for (int i = 0; i < 40; ++i)
            model.stepTriggerLevel(1);
        QVERIFY(model.triggerLevel() == 0.0);
        QCOMPARE(model.triggerLevelText(), "0.00 V");

        // The step follows the source's volts/div.
        model.channel1()->stepVoltsPerDiv(-1); // 500 mV/div
        model.stepTriggerLevel(1);
        QCOMPARE(model.triggerLevel(), 0.05);
    }

    void triggerLevelStaysOnScreen()
    {
        SettingsModel model;
        model.setTriggerLevel(3.0);
        model.channel2()->stepVoltsPerDiv(-3);
        QCOMPARE(model.triggerLevel(), 3.0); // not the source
        model.channel1()->stepVoltsPerDiv(-1);
        QCOMPARE(model.triggerLevel(), 2.0); // 4 divisions of 500 mV
        model.setTriggerSource(1); // 100 mV/div
        QCOMPARE(model.triggerLevel(), 0.4);
        QCOMPARE(model.acquisitionSettings().triggerLevel, 0.4f);

        model.setTriggerLevel(std::nan(""));
        QCOMPARE(model.triggerLevel(), 0.4);
        model.setTriggerLevel(-1e30);
        QCOMPARE(model.triggerLevel(), -0.4);
    }

    void invalidValuesAreIgnored()
    {
        SettingsModel model;
        QSignalSpy changed(&model, &SettingsModel::changed);
        for (int bad : {-1, 1000}) {
            model.setTimebaseIndex(bad);
            model.setTriggerSource(bad);
            model.channel1()->setVoltsPerDivIndex(bad);
            model.channel1()->setSignalType(bad);
            model.channel1()->setFrequencyIndex(bad);
            model.channel1()->setAmplitudeIndex(bad);
        }
        QCOMPARE(changed.count(), 0);
    }

    void everyChangeIsReportedOnce()
    {
        SettingsModel model;
        QSignalSpy changed(&model, &SettingsModel::changed);
        const std::vector<std::function<void()>> changes{
            [&] { model.setTimebaseIndex(3); },
            [&] { model.setTriggerLevel(0.5); },
            [&] { model.setTriggerSource(1); },
            [&] { model.setTriggerFalling(true); },
            [&] { model.setTriggerNormal(true); },
            [&] { model.setRunning(false); },
            [&] { model.channel1()->setEnabled(false); },
            [&] { model.channel2()->setVoltsPerDivIndex(7); },
            [&] { model.channel2()->setSignalType(int(SignalType::NoisySine)); },
            [&] { model.channel2()->setFrequencyIndex(9); },
            [&] { model.channel2()->setAmplitudeIndex(2); },
        };
        int expected = 0;
        for (const auto &change : changes) {
            change();
            QCOMPARE(changed.count(), ++expected);
            QCOMPARE(model.revision(), expected);
            change(); // the same value again
            QCOMPARE(changed.count(), expected);
        }

        const AcquisitionSettings a = model.acquisitionSettings();
        QCOMPARE(a.timebaseIndex, std::uint8_t(3));
        QCOMPARE(a.triggerLevel, 0.5f);
        QCOMPARE(a.triggerSource, std::uint8_t(1));
        QVERIFY(a.edge == TriggerEdge::Falling && a.mode == TriggerMode::Normal && !a.running);
        QCOMPARE(a.voltsPerDiv[1], 2.0f);
        const GeneratorSettings g = model.generatorSettings(true);
        QVERIFY(g.glitch && g.channels[1].type == SignalType::NoisySine);
        QCOMPARE(g.channels[1].frequencyIndex, std::uint8_t(9));
        QCOMPARE(g.channels[1].amplitude, 0.05f);
        QVERIFY(!model.generatorSettings(false).glitch);
    }

    void changesAreLogged()
    {
        SettingsModel model;
        SettingsLog log(model);
        QTest::ignoreMessage(QtInfoMsg, "timebase: 1 ms/div (record 10000 samples, 1600 points) -> "
                                        "10 \u00b5s/div (record 100 samples, 100 points)");
        model.setTimebaseIndex(0);
        QTest::ignoreMessage(QtInfoMsg, "CH2 signal: Square -> Noisy");
        model.channel2()->setSignalType(int(SignalType::NoisySine));

        // One action, two changes: the level is limited to the new scale.
        model.setTriggerLevel(3.0);
        QTest::ignoreMessage(QtInfoMsg, "CH1 scale: 1 V/div -> 500 mV/div");
        QTest::ignoreMessage(QtInfoMsg, "trigger level: 3.00 V -> 2.00 V");
        model.channel1()->stepVoltsPerDiv(-1);
        QTest::ignoreMessage(QtInfoMsg, "run state: running -> stopped");
        model.setRunning(false);
    }

    void numberFormat_data()
    {
        QTest::addColumn<double>("value");
        QTest::addColumn<int>("digits");
        QTest::addColumn<QString>("text");
        QTest::newRow("volts") << 2.0 << 3 << "2.00 V";
        QTest::newRow("millivolts") << 0.70711 << 3 << "707 mV";
        QTest::newRow("tens") << 12.345 << 3 << "12.3 V";
        QTest::newRow("microvolts") << 35e-6 << 3 << "35.0 µV";
        QTest::newRow("negative") << -0.05 << 3 << "-50.0 mV";
        QTest::newRow("zero") << 0.0 << 3 << "0.00 V";
        QTest::newRow("rounds up to next digit") << 9.996 << 3 << "10.0 V";
        QTest::newRow("rounds up to next prefix") << 999.96 << 4 << "1.000 kV";
        QTest::newRow("exact prefix") << 1000.0 << 4 << "1.000 kV";
        QTest::newRow("just below prefix") << 999.4 << 4 << "999.4 V";
        QTest::newRow("large") << 1e5 << 4 << "100.0 kV";
    }
    void numberFormat()
    {
        QFETCH(double, value);
        QFETCH(int, digits);
        QTEST(formatValue(value, "V", digits), "text");
    }
};

QTEST_GUILESS_MAIN(SettingsTest)
#include "tst_settings.moc"
