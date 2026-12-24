#include "control/SettingsLog.h"
#include "control/SoakDriver.h"

#include <QSignalSpy>
#include <QtTest>

using namespace scope;

class SoakTest : public QObject
{
    Q_OBJECT

    static QStringList changes(std::uint32_t seed, int count)
    {
        SettingsModel settings;
        SoakDriver driver(settings, seed);
        SoakSequence sequence(seed);
        QStringList result;
        for (int i = 0; i < count; ++i) {
            const SoakStep step = sequence.next();
            result << QString("%1 ms: %2").arg(step.delayMs).arg(driver.apply(step));
        }
        return result;
    }

private slots:
    void repeatable()
    {
        const QStringList first = changes(42, 2000);
        QCOMPARE(changes(42, 2000), first);
        QVERIFY(changes(43, 2000) != first);
        // Fixed values, so a change of platform or library would show.
        SoakSequence sequence(42);
        const SoakStep step = sequence.next();
        QCOMPARE(step.delayMs, 2000 + int(1608637542u % 3001u)); // the generator's first number
        QCOMPARE(int(step.kind), int(3421126067u % 8u));         // and its second
    }

    void intervals()
    {
        int shortest = 1'000'000;
        int longest = 0;
        for (std::uint32_t seed : {0u, 1u, 42u, 4294967295u}) {
            SoakSequence sequence(seed);
            for (int i = 0; i < 20'000; ++i) {
                const int delay = sequence.next().delayMs;
                shortest = std::min(shortest, delay);
                longest = std::max(longest, delay);
            }
        }
        QCOMPARE(shortest, 2000);
        QCOMPARE(longest, 5000);
    }

    void everyStepIsARealChange()
    {
        SettingsModel settings;
        SoakDriver driver(settings, 1);
        SoakSequence sequence(1);
        QSet<QString> changed;
        QSet<int> timebases;
        for (int i = 0; i < 5000; ++i) {
            const bool stopped = !settings.running();
            const auto before = describeSettings(settings);
            const double level = settings.triggerLevel();
            driver.apply(sequence.next());
            const auto after = describeSettings(settings);
            int differences = 0;
            for (qsizetype n = 0; n < after.size(); ++n) {
                if (after[n].value != before[n].value) {
                    ++differences;
                    changed << after[n].name;
                }
            }
            QVERIFY(differences >= 1 || settings.triggerLevel() != level);
            if (stopped)
                QVERIFY(settings.running());
            timebases << settings.timebaseIndex();
        }
        QCOMPARE(changed,
                 (QSet<QString>{"run state", "timebase", "trigger source", "trigger level",
                                "trigger edge", "trigger mode", "CH1 scale", "CH2 scale",
                                "CH1 signal", "CH2 signal"}));
        QCOMPARE(timebases.size(), qsizetype(kPresetCount));
    }

    void runsByItself()
    {
        QTest::ignoreMessage(QtInfoMsg, QRegularExpression("^started with seed 5:"));
        QTest::ignoreMessage(QtInfoMsg, QRegularExpression("^change 1 after \\d+ ms: "));
        SettingsModel settings;
        SoakDriver driver(settings, 5);
        QSignalSpy changed(&settings, &SettingsModel::changed);
        QElapsedTimer timer;
        timer.start();
        driver.start();
        QTRY_VERIFY_WITH_TIMEOUT(changed.count() > 0, 6000);
        QCOMPARE_GE(timer.elapsed(), 1990);
        QCOMPARE_LE(timer.elapsed(), 5500);
    }
};

QTEST_GUILESS_MAIN(SoakTest)
#include "tst_soak.moc"
