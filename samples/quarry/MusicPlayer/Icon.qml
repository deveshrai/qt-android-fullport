// An SVG icon from icons/ (Lucide), drawn sharp at the screen's density.
import QtQuick

Item {
    id: icon
    property string name
    property real size: 1.2 * Theme.em
    implicitWidth: size
    implicitHeight: size
    Image {
        anchors.fill: parent
        source: icon.name ? "qrc:/qt/qml/MusicPlayer/icons/" + icon.name + ".svg" : ""
        sourceSize: Qt.size(icon.size * Screen.devicePixelRatio, icon.size * Screen.devicePixelRatio)
        fillMode: Image.PreserveAspectFit
    }
}
