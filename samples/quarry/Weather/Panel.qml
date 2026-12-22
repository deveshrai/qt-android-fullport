// A translucent card with a small title.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: panel
    property string title
    required property real em
    default property alias content: body.data
    implicitHeight: body.implicitHeight + titleText.implicitHeight + 1.6 * em
    radius: 0.8 * em
    color: Qt.rgba(1, 1, 1, 0.06)
    border.color: Qt.rgba(1, 1, 1, 0.08)
    Text { id: titleText; x: 0.8 * panel.em; y: 0.6 * panel.em; text: panel.title.toUpperCase(); color: "#94a3b8"; font.pixelSize: panel.em * 0.62; font.letterSpacing: 1; font.bold: true }
    ColumnLayout {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: titleText.bottom
        anchors.margins: 0.8 * panel.em
        anchors.topMargin: 0.4 * panel.em
        spacing: 0.3 * panel.em
    }
}
