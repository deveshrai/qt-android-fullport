// A setting with its value: a label, the number, and a slider.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: setting
    property string label
    property string unit
    property real from: 0
    property real to: 1
    property real stepSize: 1
    property real value: 0
    property int decimals: stepSize < 1 ? 1 : 0
    signal moved(real value)
    spacing: 0.1 * Theme.em
    RowLayout {
        Layout.fillWidth: true
        spacing: 0.5 * Theme.em
        Text { Layout.fillWidth: true; text: setting.label; color: Theme.ink; elide: Text.ElideRight }
        Rectangle {
            implicitWidth: 4.2 * Theme.em
            implicitHeight: 1.9 * Theme.em
            radius: 0.35 * Theme.em
            color: "#0b1322"
            border.color: Theme.line
            Text { anchors.right: parent.right; anchors.rightMargin: 0.5 * Theme.em; anchors.verticalCenter: parent.verticalCenter
                   text: setting.value.toFixed(setting.decimals); color: Theme.ink; font.family: "monospace" }
        }
        Text { visible: setting.unit.length > 0; text: setting.unit; color: Theme.muted; font.pixelSize: 0.85 * Theme.em }
    }
    Slider {
        id: slider
        Layout.fillWidth: true
        from: setting.from
        to: setting.to
        stepSize: setting.stepSize
        snapMode: Slider.SnapAlways
        value: setting.value
        onMoved: setting.moved(value)
        implicitHeight: 2 * Theme.em
        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: slider.availableWidth
            height: 0.25 * Theme.em
            radius: height / 2
            color: "#24324a"
            Rectangle { width: slider.visualPosition * parent.width; height: parent.height; radius: height / 2; color: Theme.slider }
        }
        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: 1.2 * Theme.em
            height: width
            radius: width / 2
            color: Theme.slider
            border.color: "#0b1322"
            border.width: 0.2 * Theme.em
        }
    }
}
