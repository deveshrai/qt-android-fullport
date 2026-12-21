// A coloured dot, "y =", and the expression; the border turns red when it doesn't parse.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: field
    property string label: "y ="
    property color dot: "#4a7bff"
    property bool error: false
    property alias text: input.text

    implicitHeight: 40
    radius: 10
    color: "#0d1016"
    border.width: 1
    border.color: error ? "#ff6b6b" : "#14ffffff"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 4
        spacing: 8
        Rectangle {
            width: 10
            height: 10
            radius: 5
            color: field.dot
        }
        Text {
            text: field.label
            color: "#9aa5b8"
            font.family: "monospace"
            font.pixelSize: 14
        }
        TextField {
            id: input
            Layout.fillWidth: true
            font.pixelSize: 14
            color: "#eef1f6"
            placeholderText: "f(x)"
            placeholderTextColor: "#5a6478"
            background: null
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        }
    }
}
