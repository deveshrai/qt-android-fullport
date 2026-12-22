// The phone's navigation bar along the bottom, as Android apps have it (Material 3): a
// destination per page, its icon over its name, the current one's icon in a tinted pill.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: bar
    property var icons: []          // one per page (emoji: every Android has them)
    property var labels: []
    property var badges: []         // optional: a count per page, 0 for none
    property int current: 0
    property real em: 16
    property color accent: "#4f46e5" // the current page's name, and its pill's tint
    property color ink: "#475569"    // the other names
    property color surface: "white"
    property color divider: Qt.rgba(0, 0, 0, 0.08)
    signal picked(int index)

    implicitHeight: 4 * em
    color: surface

    Rectangle { width: parent.width; height: 1; color: bar.divider }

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
                    color: dest.on ? Qt.rgba(bar.accent.r, bar.accent.g, bar.accent.b, 0.16)
                                   : press.pressed ? Qt.rgba(bar.ink.r, bar.ink.g, bar.ink.b, 0.12) : "transparent"
                    Behavior on width { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Text {
                        anchors.centerIn: parent
                        text: bar.icons[dest.index] ?? ""
                        font.pixelSize: 1.05 * bar.em
                        opacity: dest.on ? 1 : 0.7
                    }
                    Rectangle { // a count, e.g. alerts
                        readonly property int count: bar.badges[dest.index] ?? 0
                        visible: count > 0
                        x: parent.width / 2 + 0.35 * bar.em
                        y: -0.15 * bar.em
                        width: Math.max(height, badgeText.implicitWidth + 0.5 * bar.em)
                        height: 0.95 * bar.em
                        radius: height / 2
                        color: "#dc2626"
                        Text { id: badgeText; anchors.centerIn: parent; text: parent.count; color: "white"; font.pixelSize: 0.6 * bar.em; font.bold: true }
                    }
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: pill.bottom
                    anchors.topMargin: 0.2 * bar.em
                    width: parent.width - 0.2 * bar.em
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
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
