// The machine: its screen (what it's doing and for how long), the group head and portafilter,
// the stream in the colour of what's pouring, the cup on the drip tray, and the gauges.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: machine
    required property real em
    property string status: qsTr("Ready")
    property string detail: ""
    property real elapsed: 0
    property real progress: 0
    property bool busy: false
    property color stream: "transparent"
    property bool streaming: false
    property var cupLayers: []
    property real steam: 0
    property real phase: 0
    property real water: 1
    property real beans: 1
    signal refill()

    radius: em
    color: "#2b211b"
    gradient: Gradient {
        GradientStop { position: 0; color: "#3a2d25" }
        GradientStop { position: 1; color: "#1f1813" }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: machine.em
        spacing: 0.6 * machine.em

        // The screen.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: screenCol.implicitHeight + machine.em
            radius: 0.5 * machine.em
            color: "#0f1410"
            border.color: "#3d4a3f"
            ColumnLayout {
                id: screenCol
                anchors.fill: parent
                anchors.margins: 0.5 * machine.em
                spacing: 0.2 * machine.em
                RowLayout {
                    Text { text: machine.status; color: "#9ef0b0"; font.family: "monospace"; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                    Text { text: machine.busy || machine.elapsed > 0 ? machine.elapsed.toFixed(1) + " s" : ""; color: "#9ef0b0"; font.family: "monospace" }
                }
                Text { text: machine.detail; color: "#6fae80"; font.family: "monospace"; font.pixelSize: machine.em * 0.7; elide: Text.ElideRight; Layout.fillWidth: true }
                Rectangle {
                    Layout.fillWidth: true
                    height: 0.25 * machine.em
                    color: "#1d2a21"
                    Rectangle { width: parent.width * machine.progress; height: parent.height; color: "#9ef0b0" }
                    opacity: machine.busy ? 1 : 0.3
                    Behavior on opacity { NumberAnimation { duration: 300 } }
                }
            }
        }

        // The group head, the stream and the cup.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 10 * machine.em
            Rectangle { // group head
                id: head
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width * 0.5, 9 * machine.em); height: 1.4 * machine.em
                radius: 0.3 * machine.em
                color: "#8d8a86"
                gradient: Gradient { GradientStop { position: 0; color: "#b9b6b1" } GradientStop { position: 1; color: "#6e6b67" } }
            }
            Rectangle { // portafilter
                id: portafilter
                anchors.top: head.bottom
                anchors.horizontalCenter: head.horizontalCenter
                width: head.width * 0.7; height: 0.8 * machine.em
                radius: 0.2 * machine.em
                color: "#3c3936"
                Rectangle { anchors.left: parent.right; anchors.verticalCenter: parent.verticalCenter; width: 2.5 * machine.em; height: 0.5 * machine.em; radius: height / 2; color: "#1b1917" }
            }
            Cup {
                id: bigCup
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: tray.top
                anchors.bottomMargin: -height * 0.1 // the saucer sits on the tray
                width: Math.min(parent.width, (parent.height - head.height - portafilter.height) * 1.0)
                height: width
                layers: machine.cupLayers
                steam: machine.steam
                phase: machine.phase
            }
            Rectangle { // the stream, from the spout to what's in the cup
                anchors.horizontalCenter: parent.horizontalCenter
                y: portafilter.y + portafilter.height
                width: 0.3 * machine.em
                height: Math.max(0, bigCup.y + bigCup.height * 0.75 - y)
                radius: width / 2
                color: machine.stream
                opacity: machine.streaming ? 0.95 : 0
                Behavior on opacity { NumberAnimation { duration: 250 } }
            }
            Rectangle { // drip tray
                id: tray
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width * 0.8; height: 0.7 * machine.em
                radius: 0.2 * machine.em
                color: "#4a4440"
            }
        }

        // The gauges and Refill in a row, or Refill under them in a narrow machine.
        GridLayout {
            id: levels
            Layout.fillWidth: true
            columns: machine.width >= 19 * machine.em ? 3 : 2 // the machine's width: the grid's own follows its columns
            columnSpacing: machine.em
            rowSpacing: 0.5 * machine.em
            Gauge { em: machine.em; label: qsTr("Water"); value: machine.water; Layout.fillWidth: true; Layout.minimumWidth: 4 * machine.em }
            Gauge { em: machine.em; label: qsTr("Beans"); value: machine.beans; Layout.fillWidth: true; Layout.minimumWidth: 4 * machine.em }
            Button {
                text: qsTr("Refill"); enabled: !machine.busy; onClicked: machine.refill()
                Layout.columnSpan: levels.columns === 2 ? 2 : 1
                Layout.fillWidth: levels.columns === 2
            }
        }
    }
}
