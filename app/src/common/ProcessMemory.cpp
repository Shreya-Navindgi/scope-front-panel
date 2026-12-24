#include "common/ProcessMemory.h"

#include <QFile>

namespace scope {

std::optional<ProcessMemory> parseSmapsRollup(const QByteArray &text)
{
    const auto value = [&text](const char *name) -> std::optional<qint64> {
        const qsizetype start = text.indexOf(QByteArray("\n") + name + ':');
        if (start < 0)
            return std::nullopt;
        const qsizetype from = text.indexOf(':', start) + 1;
        const QByteArray line = text.mid(from, text.indexOf('\n', from) - from).trimmed();
        bool ok = false;
        const qint64 kb = line.chopped(line.endsWith(" kB") ? 3 : 0).trimmed().toLongLong(&ok);
        return ok ? std::optional(kb) : std::nullopt;
    };
    const auto rss = value("Rss");
    const auto clean = value("Private_Clean");
    const auto dirty = value("Private_Dirty");
    if (!rss || !clean || !dirty)
        return std::nullopt;
    return ProcessMemory{*rss, *clean + *dirty, *dirty};
}

std::optional<ProcessMemory> readProcessMemory()
{
    QFile file("/proc/self/smaps_rollup");
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    return parseSmapsRollup(file.readAll());
}

} // namespace scope
