// The phone's navigation bar along the bottom, as Android apps have it (Material 3): a
// destination per page, its icon over its name, the current one's icon in a tinted pill.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: bar
    property var icons: []          // Lucide icon names
    property var labels: []
    property int current: 0
    property real em: 16
    property color accent: "#2563eb"
    property color ink: "#4b5563"
    signal picked(int index)

    implicitHeight: 4 * em
    color: "white"
    Rectangle { width: parent.width; height: 1; color: "#e5e7eb" }

    RowLayout {
        anchors.fill: parent
        anchors.topMargin: 0.55 * bar.em
        spacing: 0
        Repeater {
            model: bar.labels.length
            Item {
                id: dest
                required property int index
                readonly property bool on: index === bar.current
                Layout.fillWidth: true
                Layout.fillHeight: true
                Rectangle {
                    id: pill
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: dest.on ? 3.4 * bar.em : 2 * bar.em
                    height: 1.75 * bar.em
                    radius: height / 2
                    color: dest.on ? "#dbeafe" : press.pressed ? "#f3f4f6" : "transparent"
                    Behavior on width { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Icon { anchors.centerIn: parent; name: bar.icons[dest.index] ?? ""; color: dest.on ? "#1e3a8a" : bar.ink; size: 1.15 * bar.em }
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: pill.bottom
                    anchors.topMargin: 0.2 * bar.em
                    text: bar.labels[dest.index] ?? ""
                    color: dest.on ? bar.accent : bar.ink
                    font.pixelSize: 0.66 * bar.em
                    font.weight: dest.on ? Font.DemiBold : Font.Normal
                }
                TapHandler { id: press; onTapped: bar.picked(dest.index) }
            }
        }
    }
}
