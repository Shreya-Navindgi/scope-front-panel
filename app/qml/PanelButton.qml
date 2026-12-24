import QtQuick

// A flat touch button. With repeats set, holding it keeps clicking.
Rectangle {
    id: button

    property string text
    property string detail // second line
    property color textColor: Theme.text
    property bool selected: false
    property bool repeats: false
    property color base: Theme.button

    signal clicked

    implicitWidth: Theme.touchSize
    implicitHeight: Theme.touchSize
    radius: 4
    color: area.pressed ? Theme.pressed : selected ? Theme.selected : base

    Column {
        anchors.centerIn: parent
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: button.text
            color: button.textColor
            font.pixelSize: button.detail ? 12 : 16
            font.bold: true
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: button.detail !== ""
            text: button.detail
            color: Theme.text
            font.pixelSize: 14
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: if (!repeater.repeated) button.clicked()
        onPressed: repeater.repeated = false
    }

    Timer {
        id: repeater
        property bool repeated: false
        interval: repeated ? 80 : 400
        repeat: true
        running: button.repeats && area.pressed
        onTriggered: {
            repeated = true
            button.clicked()
        }
    }
}
