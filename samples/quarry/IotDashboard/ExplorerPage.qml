// Every topic the broker sends, live: message counts and how long ago. Pick one to see its
// last message (pretty when JSON) and make a tile from it; publish to any topic.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

Item {
    id: page
    required property real em
    signal makeTile(var tile)
    property string selected: ""
    readonly property var current: Hub.topics.find(t => t.topic === selected) || null
    readonly property bool narrow: width < 46 * em

    RowLayout {
        anchors.fill: parent
        anchors.margins: page.em
        spacing: page.em
        ColumnLayout {
            visible: !page.narrow || page.selected === ""
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            Text { text: qsTr("Explorer · %n topic(s)", "", Hub.topics.length); color: "white"; font.pixelSize: page.em * 1.5; font.bold: true }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: Hub.topics
                spacing: 0.2 * page.em
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    height: 3 * page.em
                    radius: 0.5 * page.em
                    color: page.selected === modelData.topic ? "#1e2a3a" : "#18202c"
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 0.5 * page.em
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Text { text: modelData.topic; color: "#e2e8f0"; elide: Text.ElideMiddle; Layout.fillWidth: true }
                            Text { text: modelData.payload.replace(/\s+/g, " "); color: "#64748b"; font.pixelSize: page.em * 0.7; elide: Text.ElideRight; Layout.fillWidth: true }
                        }
                        Text { text: modelData.count; color: "#94a3b8" }
                        Text { text: modelData.ago < 60 ? modelData.ago + " s" : Math.round(modelData.ago / 60) + " min"; color: "#64748b"; Layout.preferredWidth: 3.5 * page.em; horizontalAlignment: Text.AlignRight }
                    }
                    TapHandler { onTapped: page.selected = modelData.topic }
                }
            }
        }
        ColumnLayout {
            visible: !page.narrow || page.selected !== ""
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            spacing: 0.6 * page.em
            Button { visible: page.narrow; text: "‹ " + qsTr("Topics"); flat: true; onClicked: page.selected = "" }
            Text { text: page.current ? page.current.topic : qsTr("Pick a topic"); color: "white"; font.bold: true; font.pixelSize: page.em * 1.1; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
            Rectangle {
                visible: page.current !== null
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(16 * page.em, payload.implicitHeight + page.em)
                radius: 0.5 * page.em
                color: "#0b1018"
                Flickable { anchors.fill: parent; anchors.margins: 0.5 * page.em; contentHeight: payload.implicitHeight; clip: true
                    Text { id: payload; width: parent.width; text: page.current ? Hub.pretty(page.current.payload) : ""; color: "#a5f3fc"; font.family: "monospace"; wrapMode: Text.WrapAnywhere } }
            }
            Button { visible: page.current !== null; text: qsTr("Make a tile from it"); highlighted: true; onClicked: page.makeTile(Hub.tileFor(page.selected)) }
            Text { text: qsTr("Publish"); color: "white"; font.bold: true; Layout.topMargin: page.em }
            TextField { id: pubTopic; Layout.fillWidth: true; placeholderText: qsTr("Topic"); text: page.selected; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText }
            TextField { id: pubPayload; Layout.fillWidth: true; placeholderText: qsTr("Message"); inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText }
            RowLayout {
                CheckBox { id: retain; text: qsTr("Retained") }
                Button { text: qsTr("Publish"); enabled: pubTopic.text.trim() !== ""; onClicked: Hub.publish(pubTopic.text.trim(), pubPayload.text, retain.checked) }
            }
            Item { Layout.fillHeight: true }
        }
    }
}
