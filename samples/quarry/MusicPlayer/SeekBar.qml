// How far through, and where to go: tap or drag.
import QtQuick

Item {
    id: bar
    property real value: 0        // 0..1
    property color fill: "white"
    property bool dragging: drag.active || press.pressed
    property real dragValue: 0
    signal moved(real value)
    implicitHeight: 1.6 * Theme.em
    readonly property real shown: dragging ? dragValue : value

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 0.3 * Theme.em
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.18)
        Rectangle { width: parent.width * Math.max(0, Math.min(1, bar.shown)); height: parent.height; radius: parent.radius; color: bar.fill }
    }
    Rectangle {
        x: bar.width * Math.max(0, Math.min(1, bar.shown)) - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: (bar.dragging ? 1.1 : 0.8) * Theme.em
        height: width
        radius: width / 2
        color: "white"
    }
    function at(x) { return Math.max(0, Math.min(1, x / width)) }
    TapHandler { id: press; onTapped: e => bar.moved(bar.at(e.position.x)) }
    DragHandler {
        id: drag
        target: null
        xAxis.enabled: true
        yAxis.enabled: false
        onCentroidChanged: if (active) bar.dragValue = bar.at(centroid.position.x)
        onActiveChanged: if (!active) bar.moved(bar.dragValue)
    }
}
