import QtQuick

Window {
    id: window

    required property FrontPanel panel
    readonly property SettingsModel settings: panel.settings
    property string openPopup // "", "channel1", "channel2" or "trigger"

    function toggle(name) {
        openPopup = openPopup === name ? "" : name
    }

    width: 800
    height: 480
    minimumWidth: width
    maximumWidth: width
    minimumHeight: height
    maximumHeight: height
    title: "Oscilloscope"
    color: Theme.plot

    WaveformItem {
        width: 800
        height: 400
        panel: window.panel
        channel1Color: Theme.channel1
        channel2Color: Theme.channel2
        gridColor: Theme.grid
        axisColor: Theme.axis
    }

    Column {
        x: 8
        y: 4
        ChannelReadout {
            objectName: "readout1"
            visible: window.settings.channel1.enabled
            name: "CH1"
            color: Theme.channel1
            values: window.panel.readouts.channel1
        }
        ChannelReadout {
            objectName: "readout2"
            visible: window.settings.channel2.enabled
            name: "CH2"
            color: Theme.channel2
            values: window.panel.readouts.channel2
        }
    }

    Text {
        objectName: "frameRate"
        anchors { right: parent.right; rightMargin: 16 }
        y: 4
        text: window.settings.running ? window.panel.readouts.frameRate : "Stopped"
        color: Theme.text
        font.pixelSize: 14
    }

    MouseArea {
        objectName: "plotArea"
        width: 800
        height: 400
        enabled: window.openPopup !== ""
        onClicked: window.openPopup = ""
    }

    ChannelPopup {
        objectName: "channel1"
        visible: window.openPopup === "channel1"
        x: 4
        y: 396 - height
        channel: window.settings.channel1
    }
    ChannelPopup {
        objectName: "channel2"
        visible: window.openPopup === "channel2"
        x: 186
        y: 396 - height
        channel: window.settings.channel2
    }
    TriggerPopup {
        visible: window.openPopup === "trigger"
        x: 496
        y: 396 - height
        settings: window.settings
    }

    Rectangle {
        y: 400
        width: 800
        height: 80
        color: Theme.strip

        Row {
            x: Theme.spacing
            y: Theme.spacing
            height: parent.height - 2 * Theme.spacing
            spacing: Theme.spacing

            Stepper {
                objectName: "volts1"
                width: 178
                height: parent.height
                title: window.settings.channel1.enabled ? "CH1" : "CH1 off"
                titleColor: Theme.channel1
                value: window.settings.channel1.voltsPerDivText
                opened: window.openPopup === "channel1"
                onStepped: steps => window.settings.channel1.stepVoltsPerDiv(steps)
                onOpening: window.toggle("channel1")
            }
            Stepper {
                objectName: "volts2"
                width: 178
                height: parent.height
                title: window.settings.channel2.enabled ? "CH2" : "CH2 off"
                titleColor: Theme.channel2
                value: window.settings.channel2.voltsPerDivText
                opened: window.openPopup === "channel2"
                onStepped: steps => window.settings.channel2.stepVoltsPerDiv(steps)
                onOpening: window.toggle("channel2")
            }
            Stepper {
                objectName: "timebase"
                width: 170
                height: parent.height
                hasPopup: false
                title: "Time"
                value: window.settings.timebaseText
                onStepped: steps => window.settings.stepTimebase(steps)
            }
            Stepper {
                objectName: "trigger"
                width: 178
                height: parent.height
                title: (window.settings.triggerFalling ? "\u2193" : "\u2191")
                       + " CH" + (window.settings.triggerSource + 1)
                       + (window.settings.triggerNormal ? " Norm" : " Auto")
                titleColor: window.settings.triggerSource === 0 ? Theme.channel1 : Theme.channel2
                value: window.settings.triggerLevelText
                opened: window.openPopup === "trigger"
                onStepped: steps => window.settings.stepTriggerLevel(steps)
                onOpening: window.toggle("trigger")
            }
            PanelButton {
                objectName: "runStop"
                width: 72
                height: parent.height
                text: window.settings.running ? "STOP" : "RUN"
                base: window.settings.running ? Theme.stop : Theme.run
                onClicked: window.settings.running = !window.settings.running
            }
        }
    }
}
