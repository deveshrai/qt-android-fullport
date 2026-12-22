// A slider: a thin track, pink up to the handle.
import QtQuick
import QtQuick.Controls

Slider {
    id: slider
    property real em: 16
    implicitHeight: 2.4 * em
    background: Rectangle {
        x: slider.leftPadding
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: slider.availableWidth
        height: 0.3 * slider.em
        radius: height / 2
        color: "#34333b"
        Rectangle {
            width: slider.visualPosition * parent.width
            height: parent.height
            radius: height / 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "#ff3d8b" }
                GradientStop { position: 1; color: "#ff6d5a" }
            }
        }
    }
    handle: Rectangle {
        x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: 1.3 * slider.em
        height: width
        radius: width / 2
        color: "white"
        border.color: "#ff3d8b"
        border.width: 0.3 * slider.em
    }
}
