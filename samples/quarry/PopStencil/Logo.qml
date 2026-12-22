// The app's mark: a star on a pink-to-orange tile.
import QtQuick

Rectangle {
    property real size: 40
    width: size
    height: size
    radius: size * 0.24
    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop { position: 0; color: "#ff3d8b" }
        GradientStop { position: 1; color: "#ff8a3d" }
    }
    Text {
        anchors.centerIn: parent
        text: "★"
        color: "white"
        font.pixelSize: parent.size * 0.62
    }
}
