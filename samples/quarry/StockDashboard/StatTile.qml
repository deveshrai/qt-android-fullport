// A label and a value.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: tile
    property string label
    property string value
    required property real em
    implicitHeight: col.implicitHeight + 1.2 * em
    implicitWidth: 8 * em
    radius: 0.6 * em
    color: "#161b26"
    border.color: "#232a38"
    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 0.6 * tile.em
        spacing: 0.1 * tile.em
        Text { text: tile.label; color: "#94a3b8"; font.pixelSize: tile.em * 0.7 }
        Text { text: tile.value; color: "#f1f5f9"; font.pixelSize: tile.em * 1.05; font.weight: Font.DemiBold; elide: Text.ElideRight; Layout.fillWidth: true }
    }
}
