// A Lucide icon in a colour (see icons.cpp). An Item of the icon's size, so layouts see
// that size (an Image's own size would be its bitmap's, made at the screen's density).
import QtQuick

Item {
    id: icon
    property string name
    property color color: "#374151"
    property bool filled: false
    property real size: 20
    implicitWidth: size
    implicitHeight: size
    Image {
        anchors.fill: parent
        sourceSize: Qt.size(Math.ceil(icon.size * Screen.devicePixelRatio), Math.ceil(icon.size * Screen.devicePixelRatio))
        source: icon.name ? "image://icon/" + icon.name + "/" + icon.color.toString().slice(-6) + (icon.filled ? "/fill" : "") : ""
        fillMode: Image.PreserveAspectFit
    }
}
