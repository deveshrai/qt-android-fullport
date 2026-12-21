// A key on the keypad. Its role (digit, op, fn, accent, clear) picks its colours.
import QtQuick

Rectangle {
    id: key
    property string label: "7"
    property string role: "digit"
    signal clicked()

    implicitWidth: 56
    implicitHeight: 46
    radius: 10
    border.width: 1
    border.color: "#0dffffff"
    color: {
        const pressed = area.pressed, hover = area.containsMouse
        switch (role) {
        case "accent": return pressed ? "#3563d6" : hover ? "#5b8cff" : "#4a7bff"
        case "clear": return pressed ? "#6b2b31" : hover ? "#5a2a30" : "#44242a"
        case "op": return pressed ? "#3a4252" : hover ? "#323a49" : "#272d39"
        case "fn": return pressed ? "#333a48" : hover ? "#2a303c" : "#1e232d"
        default: return pressed ? "#3a4150" : hover ? "#333a47" : "#2a303b"
        }
    }

    Text {
        anchors.fill: parent
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: key.label
        color: key.role === "accent" ? "#ffffff" : key.role === "op" ? "#8fb4ff"
             : key.role === "clear" ? "#ff9a9a" : key.role === "fn" ? "#b8c2d4" : "#eef1f6"
        font.pixelSize: key.role === "digit" ? 20 : 15
        font.weight: key.role === "digit" || key.role === "accent" ? Font.DemiBold : Font.Medium
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: key.clicked()
    }
}
