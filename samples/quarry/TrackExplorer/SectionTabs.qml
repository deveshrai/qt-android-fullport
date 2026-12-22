// Tabs along the top of a page, as Android apps have them (Material 3): the names in a row,
// the current one underlined. For views of the same thing (Map, 3D); pages go in a NavBar.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: tabs
    property var labels: []
    property int current: 0
    property real em: 16
    property color accent: "#4f46e5"
    property color ink: "#475569"
    property color surface: "white"
    property color divider: Qt.rgba(0, 0, 0, 0.08)
    signal picked(int index)

    implicitHeight: 2.6 * em
    color: surface

    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: tabs.divider }
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Repeater {
            model: tabs.labels.length
            Item {
                id: tab
                required property int index
                readonly property bool on: index === tabs.current
                Layout.fillWidth: true
                Layout.fillHeight: true
                Rectangle {
                    anchors.fill: parent
                    color: press.pressed ? Qt.rgba(tabs.ink.r, tabs.ink.g, tabs.ink.b, 0.08) : "transparent"
                }
                Text {
                    id: name
                    anchors.centerIn: parent
                    text: tabs.labels[tab.index] ?? ""
                    color: tab.on ? tabs.accent : tabs.ink
                    font.weight: tab.on ? Font.DemiBold : Font.Normal
                }
                Rectangle {
                    visible: tab.on
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: name.implicitWidth + 0.8 * tabs.em
                    height: 0.18 * tabs.em
                    radius: height / 2
                    color: tabs.accent
                }
                TapHandler { id: press; onTapped: tabs.picked(tab.index) }
            }
        }
    }
}
