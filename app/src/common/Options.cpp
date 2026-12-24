#include "common/Options.h"

#include <QCommandLineParser>

namespace scope {
namespace {

constexpr int kDefaultLeak = 50;
constexpr int kMaxLeak = 1'000'000; // KB per minute

} // namespace

Options parseOptions(QStringList arguments)
{
    // Qt has no options with an optional value, so the default is filled in here.
    const qsizetype leakAt = arguments.indexOf("--inject-leak");
    if (leakAt >= 0 && (leakAt + 1 == arguments.size() || arguments[leakAt + 1].startsWith('-')))
        arguments.insert(leakAt + 1, QString::number(kDefaultLeak));

    QCommandLineParser parser;
    parser.setApplicationDescription("Front panel of a simulated 2-channel oscilloscope.");
    const QCommandLineOption help = parser.addHelpOption();
    const QCommandLineOption version = parser.addVersionOption();
    const QCommandLineOption glitch(
        "glitch", "Add a one-sample spike of 3 x the amplitude to channel 1 once per second.");
    const QCommandLineOption soak("soak", "Change a random setting every 2 to 5 seconds.");
    const QCommandLineOption seed("seed", "Seed of the soak sequence. Default: 1.", "N", "1");
    const QCommandLineOption leak(
        "inject-leak", "Leak memory on purpose. Default when no value is given: 50.", "KB-per-minute");
    const QCommandLineOption stats(
        "stats", "Where the once-per-second status line goes: stdout (default), file=<path> or off.",
        "target", "stdout");
    const QCommandLineOption log("log", "Log file. Default: logs/scope-panel.log.", "file");
    parser.addOptions({glitch, soak, seed, leak, stats, log});

    Options options;
    if (!parser.parse(arguments)) {
        options.error = parser.errorText();
        return options;
    }
    if (parser.isSet(help)) {
        options.helpText = parser.helpText();
        return options;
    }
    options.showVersion = parser.isSet(version);

    if (!parser.positionalArguments().isEmpty()) {
        options.error = QString("Unexpected argument '%1'.").arg(parser.positionalArguments().constFirst());
        return options;
    }

    options.glitch = parser.isSet(glitch);
    options.soak = parser.isSet(soak);

    bool ok = false;
    options.seed = parser.value(seed).toUInt(&ok);
    if (!ok)
        options.error = QString("Invalid seed '%1': use a whole number from 0 to 4294967295.")
                            .arg(parser.value(seed));

    if (parser.isSet(leak)) {
        const int rate = parser.value(leak).toInt(&ok);
        if (ok && rate >= 1 && rate <= kMaxLeak)
            options.leakKbPerMinute = rate;
        else
            options.error = QString("Invalid leak rate '%1': use 1 to %2 KB per minute.")
                                .arg(parser.value(leak)).arg(kMaxLeak);
    }

    const QString target = parser.value(stats);
    if (target == "off") {
        options.stats = StatsTarget::Off;
    } else if (target.startsWith("file=") && target.size() > 5) {
        options.stats = StatsTarget::File;
        options.statsFile = target.mid(5);
    } else if (target != "stdout") {
        options.error = QString("Invalid stats target '%1': use stdout, file=<path> or off.").arg(target);
    }

    if (parser.isSet(log)) {
        options.logFile = parser.value(log);
        options.logFileChosen = true;
        if (options.logFile.isEmpty())
            options.error = "The log file needs a name.";
    }
    return options;
}

} // namespace scope
