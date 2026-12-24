import QtQuick

// A label and one button per option; the current one is highlighted.
Row {
    id: row

    property string label
    property var options: []
    property int current: 0

    signal chosen(int index)

    height: Theme.touchSize
    spacing: 2

    Text {
        width: 80
        height: parent.height
        verticalAlignment: Text.AlignVCenter
        text: row.label
        color: Theme.text
        font.pixelSize: 14
    }
    Repeater {
        model: row.options
        PanelButton {
            required property int index
            required property string modelData
            objectName: row.objectName + index
            width: (row.width - 80 - row.options.length * row.spacing) / row.options.length
            text: modelData
            selected: index === row.current
            onClicked: row.chosen(index)
        }
    }
}
