import QtQuick

PanelPopup {
    id: popup

    required property ChannelSettings channel

    ChoiceRow {
        objectName: popup.objectName + "Enabled"
        width: parent.width
        label: "Channel"
        options: ["Off", "On"]
        current: popup.channel.enabled ? 1 : 0
        onChosen: index => popup.channel.enabled = index === 1
    }
    ChoiceRow {
        objectName: popup.objectName + "Type"
        width: parent.width
        label: "Signal"
        options: popup.channel.signalTypeNames
        current: popup.channel.signalType
        onChosen: index => popup.channel.signalType = index
    }
    Stepper {
        objectName: popup.objectName + "Frequency"
        width: parent.width
        height: Theme.touchSize
        hasPopup: false
        title: "Frequency"
        value: popup.channel.frequencyText
        onStepped: steps => popup.channel.stepFrequency(steps)
    }
    Stepper {
        objectName: popup.objectName + "Amplitude"
        width: parent.width
        height: Theme.touchSize
        hasPopup: false
        title: "Amplitude"
        value: popup.channel.amplitudeText
        onStepped: steps => popup.channel.stepAmplitude(steps)
    }
}
