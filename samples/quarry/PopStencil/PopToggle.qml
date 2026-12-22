// An on/off switch with its label.
import QtQuick

Item {
    id: toggle
    property bool checked: false
    property string text
    property real em: 16
    signal toggled(bool on)

    implicitHeight: 2.2 * em
    implicitWidth: track.width + 0.8 * em + label.implicitWidth
    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: 3.2 * toggle.em
        height: 1.8 * toggle.em
        radius: height / 2
        color: toggle.checked ? "#ff3d8b" : "#34333b"
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            width: parent.height - 0.4 * toggle.em
            height: width
            radius: width / 2
            y: 0.2 * toggle.em
            x: toggle.checked ? parent.width - width - 0.2 * toggle.em : 0.2 * toggle.em
            Behavior on x { NumberAnimation { duration: 120 } }
            color: "white"
        }
    }
    Text {
        id: label
        anchors.left: track.right
        anchors.leftMargin: 0.8 * toggle.em
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideRight
        text: toggle.text
        color: "#f4f3f7"
    }
    TapHandler { onTapped: toggle.toggled(!toggle.checked) }
}
