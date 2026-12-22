// A rounded panel with an optional title; what's put inside goes under it.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: card
    property string title
    required property real em
    default property alias content: body.data
    implicitHeight: body.implicitHeight + (title ? heading.implicitHeight + 0.4 * em : 0) + 1.6 * em
    radius: 0.8 * em
    color: "#161b26"
    border.color: "#232a38"
    Text { id: heading; visible: card.title !== ""; x: 0.9 * card.em; y: 0.7 * card.em; text: card.title; color: "#94a3b8"; font.bold: true; font.pixelSize: card.em * 0.7 }
    ColumnLayout {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: card.title ? heading.bottom : parent.top
        anchors.margins: 0.9 * card.em
        anchors.topMargin: card.title ? 0.4 * card.em : 0.8 * card.em
        spacing: 0.3 * card.em
    }
}
