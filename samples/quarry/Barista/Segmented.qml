// A row of choices, one picked (size, milk).
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: seg
    property var model: []
    property int current: 0
    required property real em
    signal chosen(int index)

    implicitHeight: 2.1 * em
    radius: 0.5 * em
    color: "#f1ebe4"
    RowLayout {
        anchors.fill: parent
        anchors.margins: 0.15 * seg.em
        spacing: 0.15 * seg.em
        Repeater {
            model: seg.model
            Rectangle {
                required property string modelData
                required property int index
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 0.4 * seg.em
                color: index === seg.current ? "white" : "transparent"
                border.color: index === seg.current ? "#e0d5ca" : "transparent"
                Text { anchors.centerIn: parent; text: parent.modelData; color: parent.index === seg.current ? "#3b2a20" : "#8a7b6f"; font.weight: parent.index === seg.current ? Font.DemiBold : Font.Normal }
                TapHandler { onTapped: seg.chosen(parent.index) }
            }
        }
    }
}
