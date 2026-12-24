#pragma once

#include "control/SettingsModel.h"

#include <QtQmlIntegration>

namespace scope {

// Makes the settings classes known to QML, so that they need not depend on it.
struct SettingsModelForQml {
    Q_GADGET
    QML_FOREIGN(scope::SettingsModel)
    QML_NAMED_ELEMENT(SettingsModel)
    QML_UNCREATABLE("Created by the application")
};

struct ChannelSettingsForQml {
    Q_GADGET
    QML_FOREIGN(scope::ChannelSettings)
    QML_NAMED_ELEMENT(ChannelSettings)
    QML_UNCREATABLE("Created by the application")
};

} // namespace scope
