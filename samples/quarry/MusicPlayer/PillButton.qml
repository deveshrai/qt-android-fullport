// A text button with an optional icon: filled (the main action) or quiet.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: b
    property string text
    property string icon
    property bool filled: false
    property color tint: Theme.accent
    property color textColor: filled ? "white" : Theme.ink
    signal clicked()
    implicitHeight: 2.6 * Theme.em
    implicitWidth: row.implicitWidth + 1.8 * Theme.em
    radius: height / 2
    color: filled ? (tap.pressed ? Qt.darker(tint, 1.2) : tint) : (tap.pressed ? Theme.raised : Theme.card)
    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 0.5 * Theme.em
        Icon { visible: b.icon !== ""; name: b.icon; size: 1.1 * Theme.em }
        Text { text: b.text; color: b.textColor; font.weight: Font.DemiBold; visible: text !== "" }
    }
    TapHandler { id: tap; onTapped: b.clicked() }
}
