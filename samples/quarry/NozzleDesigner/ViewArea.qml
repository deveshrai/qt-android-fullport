// The nozzle as the chosen view shows it: the profile to scale, the model in 3D (drawn by
// the GPU), or the flow.
import QtQuick
import QtQuick.Layouts
import NozzleDesigner

Rectangle {
    id: area
    property int view: 0
    property alias scene: scene
    property bool compact: false
    radius: compact ? 0 : 0.8 * Theme.em
    color: "#0b1322"
    border.color: compact ? "transparent" : Theme.line
    clip: true

    ProfileView { anchors.fill: parent; em: Theme.em; visible: area.view === 0 }

    Item {
        anchors.fill: parent
        visible: area.view === 1
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            radius: area.radius
            gradient: Gradient { GradientStop { position: 0; color: "#101b2e" } GradientStop { position: 1; color: "#080d18" } }
        }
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
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 0.8 * Theme.em
            elide: Text.ElideRight
            text: qsTr("Drag to turn · right-drag or two fingers to slide · scroll or pinch to zoom · double-click to frame")
            color: Theme.faint
            font.pixelSize: 0.75 * Theme.em
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0.8 * Theme.em
        visible: area.view === 2
        spacing: 0.4 * Theme.em
        FlowView { Layout.fillWidth: true; Layout.fillHeight: true; em: Theme.em }
        Flow {
            Layout.fillWidth: true
            Layout.preferredWidth: 0 // as wide as the view, wrapping, never wider
            spacing: 1.2 * Theme.em
            Repeater {
                model: [[qsTr("Mach number"), "#38bdf8"], [qsTr("Pressure / chamber"), "#f97316"], [qsTr("Temperature / chamber"), "#a78bfa"]]
                Row {
                    required property var modelData
                    spacing: 0.4 * Theme.em
                    Rectangle { width: Theme.em; height: 0.2 * Theme.em; radius: height / 2; color: parent.modelData[1]; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: parent.modelData[0]; color: Theme.muted; font.pixelSize: 0.8 * Theme.em }
                }
            }
        }
    }
}
