#pragma once

#include <QString>
#include <QStringList>

#include <optional>

namespace scope {

enum class StatsTarget { Stdout, File, Off };

struct Options {
    bool glitch = false;
    bool soak = false;
    quint32 seed = 1;
    std::optional<int> leakKbPerMinute;
    StatsTarget stats = StatsTarget::Stdout;
    QString statsFile;
    QString logFile = "logs/scope-panel.log";
    bool logFileChosen = false;

    QString error;    // not empty: do not start
    QString helpText; // not empty: print and exit
    bool showVersion = false;
};

// The first argument is the program's name.
Options parseOptions(QStringList arguments);

} // namespace scope
