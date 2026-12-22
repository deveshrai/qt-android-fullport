// A switch, drawn to match.
import QtQuick

Rectangle {
    id: t
    property bool checked
    signal toggled(bool on)
    implicitWidth: 2.6 * Theme.em
    implicitHeight: 1.45 * Theme.em
    radius: height / 2
    color: checked ? Theme.sky : Theme.raised
    border.color: checked ? Theme.sky : Theme.line
    Rectangle {
        width: parent.height - 0.4 * Theme.em
        height: width
        radius: width / 2
        y: 0.2 * Theme.em
        x: t.checked ? parent.width - width - 0.2 * Theme.em : 0.2 * Theme.em
        color: t.checked ? Theme.bg : Theme.muted
        Behavior on x { NumberAnimation { duration: 120 } }
    }
    TapHandler { onTapped: t.toggled(!t.checked) }
}
