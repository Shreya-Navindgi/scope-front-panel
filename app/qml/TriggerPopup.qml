import QtQuick

PanelPopup {
    id: popup

    required property SettingsModel settings

    ChoiceRow {
        objectName: "triggerSource"
        width: parent.width
        label: "Source"
        options: ["CH1", "CH2"]
        current: popup.settings.triggerSource
        onChosen: index => popup.settings.triggerSource = index
    }
    ChoiceRow {
        objectName: "triggerEdge"
        width: parent.width
        label: "Edge"
        options: ["Rising", "Falling"]
        current: popup.settings.triggerFalling ? 1 : 0
        onChosen: index => popup.settings.triggerFalling = index === 1
    }
    ChoiceRow {
        objectName: "triggerMode"
        width: parent.width
        label: "Mode"
        options: ["Auto", "Normal"]
        current: popup.settings.triggerNormal ? 1 : 0
        onChosen: index => popup.settings.triggerNormal = index === 1
    }
}
