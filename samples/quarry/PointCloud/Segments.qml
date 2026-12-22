// Choices side by side, the current one in teal.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: seg
    property var items: []
    property int current: 0
    signal picked(int index)
    implicitHeight: 2.5 * Theme.em
    implicitWidth: row.implicitWidth + 0.5 * Theme.em
    radius: 0.55 * Theme.em
    color: "#0b1322"
    border.color: Theme.line
    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 0.25 * Theme.em
        spacing: 0.15 * Theme.em
        Repeater {
            model: seg.items
            Rectangle {
                id: cell
                required property int index
                required property string modelData
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitWidth: name.implicitWidth + 1.4 * Theme.em
                radius: 0.4 * Theme.em
                color: index === seg.current ? Theme.accent : (tap.pressed ? "#16233a" : "transparent")
                Text {
                    id: name
                    anchors.centerIn: parent
                    width: Math.min(implicitWidth, parent.width - 0.3 * Theme.em)
                    elide: Text.ElideRight
                    text: cell.modelData
                    color: cell.index === seg.current ? Theme.accentInk : Theme.ink
                    font.weight: cell.index === seg.current ? Font.DemiBold : Font.Normal
                }
                TapHandler { id: tap; onTapped: seg.picked(cell.index) }
            }
        }
    }
}
