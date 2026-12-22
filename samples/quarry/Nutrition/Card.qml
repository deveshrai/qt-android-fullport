// A white rounded panel with an optional title.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: card
    property string title
    required property real em
    default property alias content: body.data
    implicitHeight: body.implicitHeight + (title ? heading.implicitHeight + 0.4 * em : 0) + 1.8 * em
    radius: 0.9 * em
    color: "white"
    border.color: "#e3ebe6"
    Text { id: heading; visible: card.title !== ""; x: em; y: 0.8 * em; text: card.title; color: "#1f2d27"; font.bold: true; font.pixelSize: em * 0.95 }
    ColumnLayout {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: card.title ? heading.bottom : parent.top
        anchors.margins: card.em
        anchors.topMargin: card.title ? 0.5 * card.em : card.em
        spacing: 0.4 * card.em
    }
}
