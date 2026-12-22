// A one-line text field, drawn to match.
import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: f
    color: Theme.ink
    placeholderTextColor: Theme.faint
    selectionColor: Theme.accent
    selectedTextColor: "white"
    leftPadding: 0.7 * Theme.em
    rightPadding: 0.7 * Theme.em
    implicitHeight: 2.6 * Theme.em
    background: Rectangle {
        radius: 0.5 * Theme.em
        color: Theme.card
        border.color: f.activeFocus ? Theme.accent : Theme.line
    }
}
