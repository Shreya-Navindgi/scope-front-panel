import QtQuick

// One channel's measurements in fixed columns, so the numbers do not jump.
Row {
    id: row

    property string name
    property color color
    property var values

    component Cell: Text {
        color: row.color
        font.pixelSize: 14
    }

    Cell { width: 40; text: row.name; font.bold: true }
    Cell { width: 110; text: "Vpp " + row.values.vpp }
    Cell { width: 120; text: "Vrms " + row.values.vrms }
    Cell { width: 110; text: "f " + row.values.frequency }
}
