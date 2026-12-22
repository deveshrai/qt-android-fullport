// A button with an icon and (when there's room) a word: plain, primary (blue) or danger (red).
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: button
    property string icon
    property string text
    property bool primary: false
    property bool danger: false
    property bool dark: false // on the viewer's black
    property real em: 16
    signal clicked()

    readonly property color ink: !enabled ? "#9ca3af" : primary || (danger && text) ? "white" : danger ? "#dc2626" : dark ? "white" : "#111827"
    implicitHeight: 2.4 * em
    implicitWidth: row.implicitWidth + (text ? 1.6 : 1.0) * em
    radius: 0.5 * em
    opacity: enabled ? 1 : 0.6
    color: primary ? (tap.pressed ? "#1d4ed8" : "#2563eb")
         : danger && text ? (tap.pressed ? "#b91c1c" : "#dc2626")
         : dark ? (tap.pressed ? "#3f3f46" : "#27272a")
         : tap.pressed ? "#f3f4f6" : "white"
    border.width: primary || dark || (danger && text) ? 0 : 1
    border.color: "#d1d5db"
    Accessible.role: Accessible.Button
    Accessible.name: text

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 0.4 * button.em
        Icon { visible: !!button.icon; name: button.icon; color: button.ink; size: 1.1 * button.em }
        Text { visible: !!button.text; text: button.text; color: button.ink; font.weight: Font.DemiBold }
    }
    TapHandler { id: tap; enabled: button.enabled; onTapped: button.clicked() }
}
