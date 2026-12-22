// A button: filled (the main action), or quiet (outlined).
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: b
    property string text
    property string icon
    property bool filled: true
    property bool active: true
    property color tint: Theme.accent
    signal clicked()

    implicitHeight: 2.5 * Theme.em
    implicitWidth: row.implicitWidth + 1.6 * Theme.em
    radius: 0.5 * Theme.em
    opacity: active ? 1 : 0.45
    color: filled ? (tap.pressed ? Qt.darker(tint, 1.2) : tint) : (tap.pressed ? Theme.raised : "transparent")
    border.width: filled ? 0 : 1
    border.color: Theme.line

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 0.45 * Theme.em
        Icon { visible: b.icon !== ""; name: b.icon; size: 1.05 * Theme.em }
        Text {
            text: b.text
            visible: text !== ""
            color: b.filled ? Theme.accentInk : Theme.ink
            font.weight: Font.DemiBold
        }
    }
    TapHandler { id: tap; enabled: b.active; onTapped: b.clicked() }
}
