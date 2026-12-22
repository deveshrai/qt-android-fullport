// The scan in 3D, with the buttons for where to look from and, over it while it works,
// what it's doing.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PointCloud

Rectangle {
    id: area
    property alias view: scene
    property bool compact: false
    radius: compact ? 0 : 0.8 * Theme.em
    color: "#0c1424"
    border.color: compact ? "transparent" : Theme.line
    clip: true

    SceneView {
        id: scene
        anchors.fill: parent
        anchors.margins: 1
        PinchHandler {
            target: null
            onScaleChanged: (delta) => scene.zoomBy(delta)
            onTranslationChanged: (delta) => scene.slideBy(delta.x, delta.y)
        }
    }

    Flow {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 0.8 * Theme.em
        spacing: 0.4 * Theme.em
        visible: Scan.hasCloud
        Repeater {
            model: [qsTr("Fit"), qsTr("Top"), qsTr("Front"), qsTr("Side"), qsTr("3D")]
            Button2 {
                required property int index
                required property string modelData
                implicitHeight: 2.2 * Theme.em
                width: Math.max(3 * Theme.em, implicitWidth)
                text: modelData
                onClicked: Scan.look(index)
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.em, 24 * Theme.em)
        visible: !Scan.hasCloud && !Scan.busy
        Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; color: Theme.muted
               text: qsTr("Open a point cloud, or pick a sample, to begin.") }
    }

    Rectangle {
        anchors.fill: parent
        visible: Scan.busy
        color: Qt.rgba(0.04, 0.06, 0.1, 0.72)
        ColumnLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - 2 * Theme.em, 20 * Theme.em)
            spacing: 0.6 * Theme.em
            Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; text: Scan.busyText + "…"; color: Theme.ink }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 0.35 * Theme.em
                radius: height / 2
                color: "#24324a"
                Rectangle { width: parent.width * Scan.progress; height: parent.height; radius: height / 2; color: Theme.accent }
            }
        }
    }
}
