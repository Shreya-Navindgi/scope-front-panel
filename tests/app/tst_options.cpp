#include "common/Options.h"

#include <QtTest>

using namespace scope;

class OptionsTest : public QObject
{
    Q_OBJECT

    static Options parse(const QString &line)
    {
        return parseOptions(QStringList{"scope-panel"} + line.split(' ', Qt::SkipEmptyParts));
    }

private slots:
    void defaults()
    {
        const Options o = parse("");
        QCOMPARE(o.error, "");
        QVERIFY(!o.glitch && !o.soak && !o.leakKbPerMinute && !o.showVersion);
        QCOMPARE(o.seed, 1u);
        QVERIFY(o.stats == StatsTarget::Stdout);
        QCOMPARE(o.logFile, "logs/scope-panel.log");
        QVERIFY(!o.logFileChosen);
    }

    void everyFlag()
    {
        const Options o = parse("--glitch --soak --seed 42 --inject-leak 120 "
                                "--stats file=/dev/shm/s.json --log /tmp/a.log");
        QCOMPARE(o.error, "");
        QVERIFY(o.glitch && o.soak && o.logFileChosen);
        QCOMPARE(o.seed, 42u);
        QCOMPARE(o.leakKbPerMinute, 120);
        QVERIFY(o.stats == StatsTarget::File);
        QCOMPARE(o.statsFile, "/dev/shm/s.json");
        QCOMPARE(o.logFile, "/tmp/a.log");
        QVERIFY(parse("--stats off").stats == StatsTarget::Off);
        QVERIFY(parse("--help").helpText.contains("--inject-leak"));
        QVERIFY(parse("--version").showVersion);
    }

    void leakRateIsOptional()
    {
        QCOMPARE(parse("--inject-leak").leakKbPerMinute, 50);
        QCOMPARE(parse("--inject-leak --soak").leakKbPerMinute, 50);
        QVERIFY(parse("--inject-leak --soak").soak);
        QCOMPARE(parse("--soak --inject-leak 7 --stats off").leakKbPerMinute, 7);
        QCOMPARE(parse("--inject-leak=30").leakKbPerMinute, 30);
    }

    void invalid_data()
    {
        QTest::addColumn<QString>("line");
        for (const char *line : {"--bogus", "extra", "--seed x", "--seed -1", "--seed 4294967296",
                                 "--inject-leak 0", "--inject-leak abc", "--inject-leak 1.5",
                                 "--inject-leak 99999999", "--stats", "--stats socket",
                                 "--stats file=", "--log"})
            QTest::newRow(line) << line;
    }
    void invalid()
    {
        QFETCH(QString, line);
        QVERIFY(!parse(line).error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(OptionsTest)
#include "tst_options.moc"
