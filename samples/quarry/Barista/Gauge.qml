// A reading as a bar, red when low.
import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: gauge
    property string label
    property real value: 1
    required property real em
    spacing: 0.2 * em
    RowLayout {
        Layout.fillWidth: true
        Text { text: gauge.label; color: "#cbbfb3"; font.pixelSize: gauge.em * 0.65; Layout.fillWidth: true }
        Text { text: Math.round(gauge.value * 100) + "%"; color: gauge.value < 0.2 ? "#f87171" : "#cbbfb3"; font.pixelSize: gauge.em * 0.65 }
    }
    Rectangle {
        Layout.fillWidth: true
        height: 0.35 * gauge.em
        radius: height / 2
        color: "#2a211b"
        Rectangle {
            width: parent.width * gauge.value
            height: parent.height
            radius: height / 2
            color: gauge.value < 0.2 ? "#ef4444" : "#e0a96d"
            Behavior on width { NumberAnimation { duration: 300 } }
        }
    }
}
