#pragma once

#include "control/SettingsModel.h"

#include <QList>

namespace scope {

struct NamedValue {
    QString name;
    QString value;
};

// Every setting as text, in a fixed order.
QList<NamedValue> describeSettings(const SettingsModel &settings);

// Logs the old and new value of every change, whoever made it.
class SettingsLog : public QObject
{
    Q_OBJECT

public:
    explicit SettingsLog(const SettingsModel &settings, QObject *parent = nullptr);

private:
    void logChanges();

    const SettingsModel &m_settings;
    QList<NamedValue> m_last;
};

} // namespace scope
