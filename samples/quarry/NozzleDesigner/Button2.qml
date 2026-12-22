// A button: teal for the main action, dark otherwise.
import QtQuick

Rectangle {
    id: button
    property string text
    property bool primary: false
    signal clicked()
    implicitWidth: label.implicitWidth + 2 * Theme.em
    implicitHeight: 2.6 * Theme.em
    radius: 0.5 * Theme.em
    opacity: enabled ? 1 : 0.45
    color: primary ? (tap.pressed ? "#1fa3dd" : Theme.accent) : (tap.pressed ? "#1c2a40" : "#172235")
    border.color: primary ? "transparent" : Theme.line
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 0.8 * Theme.em)
        elide: Text.ElideRight
        text: button.text
        color: button.primary ? Theme.accentInk : Theme.ink
        font.weight: button.primary ? Font.Bold : Font.Normal
    }
    TapHandler { id: tap; onTapped: button.clicked() }
}
