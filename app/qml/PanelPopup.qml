import QtQuick

// A panel just above the control strip. It stays inside the window, because the
// target has a single full-screen window.
Rectangle {
    default property alias rows: column.data

    width: 300
    height: column.height + 16
    radius: 6
    color: Theme.popup
    border.color: Theme.axis

    MouseArea { anchors.fill: parent } // keeps taps between buttons from closing it

    Column {
        id: column
        x: 8
        y: 8
        width: parent.width - 16
        spacing: 4
    }
}
