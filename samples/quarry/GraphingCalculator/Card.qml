// The rounded panels. What goes inside is laid out in a column.
import QtQuick
import QtQuick.Layouts

Rectangle {
    default property alias content: column.data
    color: "#161a22"
    radius: 16
    border.width: 1
    border.color: "#10ffffff"

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
    }
}
