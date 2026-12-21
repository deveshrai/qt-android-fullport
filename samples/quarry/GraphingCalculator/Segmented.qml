// A row of pills, one picked: DEG/RAD and 2D/3D.
import QtQuick

Rectangle {
    id: seg
    property var items: ["2D graph", "3D surface"]
    property int current: 0
    signal picked(int index)

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 36
    radius: 10
    color: "#0d1016"
    border.width: 1
    border.color: "#10ffffff"

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 2
        Repeater {
            model: seg.items
            Rectangle {
                required property int index
                required property string modelData
                width: Math.max(84, label.implicitWidth + 24)
                height: 30
                radius: 8
                color: index === seg.current ? "#4a7bff" : area.containsMouse ? "#10ffffff" : "transparent"
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: parent.index === seg.current ? "#ffffff" : "#9aa5b8"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        seg.current = parent.index
                        seg.picked(parent.index)
                    }
                }
            }
        }
    }
}
