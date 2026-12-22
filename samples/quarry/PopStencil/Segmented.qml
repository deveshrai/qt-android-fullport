// Choices side by side in a dark pill, the current one in pink.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: seg
    property var items: []
    property int current: 0
    property real em: 16
    signal picked(int index)

    implicitHeight: 2.8 * em
    implicitWidth: row.implicitWidth + 0.6 * em
    radius: 0.7 * em
    color: "#121116"
    border.color: "#26252c"
    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 0.3 * seg.em
        spacing: 0.2 * seg.em
        Repeater {
            model: seg.items
            Rectangle {
                id: cell
                required property int index
                required property string modelData
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitWidth: name.implicitWidth + 1.6 * seg.em
                radius: 0.5 * seg.em
                color: index === seg.current ? "#ff3d8b" : (tap.pressed ? "#1f1e25" : "transparent")
                Text {
                    id: name
                    anchors.centerIn: parent
                    width: Math.min(implicitWidth, parent.width - 0.4 * seg.em)
                    elide: Text.ElideRight
                    text: cell.modelData
                    color: cell.index === seg.current ? "white" : "#d6d4de"
                    font.weight: cell.index === seg.current ? Font.DemiBold : Font.Normal
                }
                TapHandler { id: tap; onTapped: seg.picked(cell.index) }
            }
        }
    }
}
