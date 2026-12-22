// A choice of a few, side by side: the current one raised.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: seg
    property var labels: []
    property int current: 0
    signal picked(int index)
    implicitHeight: 2.6 * Theme.em
    radius: 0.6 * Theme.em
    color: Theme.card
    RowLayout {
        anchors.fill: parent
        anchors.margins: 0.25 * Theme.em
        spacing: 0.2 * Theme.em
        Repeater {
            model: seg.labels.length
            Rectangle {
                required property int index
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 0.45 * Theme.em
                color: index === seg.current ? Theme.raised : "transparent"
                Text {
                    anchors.centerIn: parent
                    text: seg.labels[parent.index]
                    color: parent.index === seg.current ? Theme.ink : Theme.muted
                    font.weight: parent.index === seg.current ? Font.DemiBold : Font.Normal
                }
                TapHandler { onTapped: seg.picked(parent.index) }
            }
        }
    }
}
