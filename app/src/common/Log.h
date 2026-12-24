#pragma once

#include <QLoggingCategory>

// One category per component, for filtering with QT_LOGGING_RULES. Messages at
// info level must never be per sample, block, record or frame.
namespace scope {

Q_DECLARE_LOGGING_CATEGORY(lcStartup)
Q_DECLARE_LOGGING_CATEGORY(lcSignal)
Q_DECLARE_LOGGING_CATEGORY(lcSettings)
Q_DECLARE_LOGGING_CATEGORY(lcSoak)
Q_DECLARE_LOGGING_CATEGORY(lcLeak)
Q_DECLARE_LOGGING_CATEGORY(lcStats)
Q_DECLARE_LOGGING_CATEGORY(lcPerformance)
Q_DECLARE_LOGGING_CATEGORY(lcMemory)

} // namespace scope
