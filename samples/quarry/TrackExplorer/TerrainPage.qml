// The activity in 3D: the ground from elevation tiles (or the track's own heights offline).
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TrackExplorer

Item {
    id: page
    required property real em
    property int cursor: -1
    property bool active: false
    Rectangle { // the sky, behind the ground
        anchors.fill: parent
        gradient: Gradient { GradientStop { position: 0; color: "#0b1220" } GradientStop { position: 1; color: "#1e293b" } }
    }
    TerrainView {
        id: view
        anchors.fill: parent
        track: page.active ? Library.terrain : []
        cursor: page.cursor
        flying: false
    }
    Rectangle {
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        anchors.margins: page.em
        height: bar.implicitHeight + page.em
        radius: 0.6 * page.em
        color: Qt.rgba(1, 1, 1, 0.9)
        RowLayout {
            id: bar
            anchors.fill: parent
            anchors.margins: 0.5 * page.em
            Button { text: view.flying ? qsTr("Stop") : qsTr("Fly around"); onClicked: view.flying = !view.flying }
            Text { text: qsTr("Heights ×%1").arg(exag.value.toFixed(1)); color: "#0f172a" }
            Slider { id: exag; Layout.fillWidth: true; from: 1; to: 3; value: 1.5; onMoved: view.exaggeration = value }
            Text { text: view.fromTiles ? qsTr("Ground: elevation tiles") : qsTr("Ground: from the track"); color: "#64748b"; font.pixelSize: page.em * 0.75 }
        }
    }
    PinchHandler { target: null; onScaleChanged: delta => view.zoomBy(delta) }
    Text { anchors.left: parent.left; anchors.top: parent.top; anchors.margins: page.em; color: "#cbd5e1"
           text: Library.summary.name ? Library.summary.name + qsTr(" · drag to turn, pinch or scroll to zoom") : qsTr("Pick an activity") }
}
