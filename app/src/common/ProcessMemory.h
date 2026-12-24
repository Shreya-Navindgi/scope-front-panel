#pragma once

#include <QByteArray>

#include <optional>

namespace scope {

struct ProcessMemory {
    qint64 rssKb = 0; // resident, including shared library pages
    qint64 ussKb = 0; // resident and used by this process only
    // The written part of USS. The rest is library pages, which leave USS when
    // another process loads the same library.
    qint64 privateDirtyKb = 0;
};

// From the text of /proc/<pid>/smaps_rollup.
std::optional<ProcessMemory> parseSmapsRollup(const QByteArray &text);

// This process. The kernel walks all its pages, so call it rarely.
std::optional<ProcessMemory> readProcessMemory();

} // namespace scope
