// Alerts: readings past a tile's limits, newest first; active ones in red.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

Item {
    id: page
    required property real em
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.em
        spacing: page.em
        RowLayout {
            Layout.fillWidth: true
            Text { text: qsTr("Alerts"); color: "white"; font.pixelSize: page.em * 1.5; font.bold: true; Layout.fillWidth: true }
            Button { text: qsTr("Clear the ended ones"); onClicked: Hub.clearAlerts() }
        }
        Text { visible: Hub.alerts.length === 0; text: qsTr("No alerts. Give a tile limits (✏️ on the tile) and readings past them show here."); color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 0.4 * page.em
            model: Hub.alerts
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                height: col.implicitHeight + page.em
                radius: 0.6 * page.em
                color: modelData.active ? "#3b1414" : "#18202c"
                border.color: modelData.active ? "#ef4444" : "#232e3e"
                ColumnLayout {
                    id: col
                    anchors.fill: parent
                    anchors.margins: 0.5 * page.em
                    Text { text: modelData.message; color: "white"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Text { color: "#94a3b8"; font.pixelSize: page.em * 0.75
                           text: qsTr("Since %1").arg(Qt.formatTime(new Date(modelData.since), "HH:mm:ss")) + (modelData.active ? qsTr(" · still on") : qsTr(" · ended %1").arg(Qt.formatTime(new Date(modelData.ended), "HH:mm:ss"))) }
                }
            }
        }
    }
}
