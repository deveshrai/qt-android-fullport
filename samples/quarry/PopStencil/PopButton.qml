// A rounded button: pink to orange for the main action, dark otherwise.
import QtQuick

Rectangle {
    id: button
    property string text
    property bool primary: true
    property real em: 16
    signal clicked()

    implicitWidth: label.implicitWidth + 2.4 * em
    implicitHeight: 2.8 * em
    radius: primary ? height / 2 : 0.5 * em
    opacity: enabled ? 1 : 0.4
    color: primary ? "transparent" : (tap.pressed ? "#2c2b33" : "#212027")
    gradient: primary ? pop : null
    Gradient {
        id: pop
        orientation: Gradient.Horizontal
        GradientStop { position: 0; color: tap.pressed ? "#e0306f" : "#ff3d8b" }
        GradientStop { position: 1; color: tap.pressed ? "#e07530" : "#ff8a3d" }
    }
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 1.2 * button.em)
        elide: Text.ElideRight
        text: button.text
        color: "white"
        font.weight: button.primary ? Font.Bold : Font.Normal
    }
    TapHandler { id: tap; enabled: button.enabled; onTapped: button.clicked() }
}
