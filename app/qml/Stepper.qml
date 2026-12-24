import QtQuick

// A value between a minus and a plus button.
Row {
    id: stepper

    property string title
    property string value
    property color titleColor: Theme.text
    property bool opened: false
    property bool hasPopup: true

    signal stepped(int steps)
    signal opening

    spacing: 2

    PanelButton {
        objectName: stepper.objectName + "Down"
        height: stepper.height
        text: "\u2212"
        repeats: true
        onClicked: stepper.stepped(-1)
    }
    PanelButton {
        objectName: stepper.objectName + "Label"
        width: stepper.width - 2 * (Theme.touchSize + stepper.spacing)
        height: stepper.height
        text: stepper.title
        detail: stepper.value
        textColor: stepper.titleColor
        selected: stepper.opened
        enabled: stepper.hasPopup
        base: stepper.hasPopup ? Theme.button : Theme.strip
        onClicked: stepper.opening()
    }
    PanelButton {
        objectName: stepper.objectName + "Up"
        height: stepper.height
        text: "+"
        repeats: true
        onClicked: stepper.stepped(1)
    }
}
