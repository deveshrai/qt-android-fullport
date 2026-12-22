// A round icon button: plain, or filled white (play).
import QtQuick

Rectangle {
    id: b
    property string icon
    property bool filled: false
    property bool on: false        // shuffle, repeat: lit when on
    property real size: 2.6 * Theme.em
    signal clicked()
    implicitWidth: size
    implicitHeight: size
    radius: size / 2
    color: filled ? (tap.pressed ? "#d9dbe2" : "white") : tap.pressed ? Theme.raised : "transparent"
    Icon { anchors.centerIn: parent; name: b.icon; size: b.size * (b.filled ? 0.42 : 0.46); opacity: b.filled || b.on ? 1 : 0.75 }
    Rectangle { // the lit dot
        visible: b.on
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: b.size * 0.08
        width: 0.25 * Theme.em; height: width; radius: width / 2
        color: Theme.accent
    }
    TapHandler { id: tap; onTapped: b.clicked() }
}
