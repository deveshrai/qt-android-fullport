// An album's or show's picture; without one, its two letters on its colour.
import QtQuick

Rectangle {
    id: c
    property string source
    property string letters
    property color tint: "#6366f1"
    radius: Math.min(width * 0.08, 0.6 * Theme.em)
    color: tint
    clip: true
    gradient: img.status === Image.Ready ? null : grad
    Gradient {
        id: grad
        GradientStop { position: 0; color: Qt.lighter(c.tint, 1.15) }
        GradientStop { position: 1; color: Qt.darker(c.tint, 1.8) }
    }
    Text {
        visible: img.status !== Image.Ready
        anchors.centerIn: parent
        text: c.letters
        color: "white"
        opacity: 0.9
        font.pixelSize: c.height * 0.32
        font.weight: Font.Bold
    }
    Image {
        id: img
        anchors.fill: parent
        source: c.source
        sourceSize: Qt.size(Math.ceil(c.width * Screen.devicePixelRatio), Math.ceil(c.height * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true
    }
}
