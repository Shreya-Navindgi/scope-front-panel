#pragma once

#include <QString>

namespace scope {

// Sends all Qt messages, including QML warnings, to a log file:
//   2026-12-24T10:15:00.000Z INFO  scope.startup [scope-panel] message
// Warnings also go to the terminal, unless that would mean waiting.
//
// An existing file is kept as <path>.previous and missing folders are created.
// If the file cannot be opened, error is set and false returned; warnings then
// still reach the terminal.
bool startLogging(const QString &path, QString *error);

// Closes the file and restores the previous message handler.
void stopLogging();

} // namespace scope
