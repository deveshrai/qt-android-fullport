// A tile's settings: kind, title, topic, command topic, JSON field, unit, range, colour,
// limits. Remove and reorder are here too.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

Popup {
    id: sheet
    required property real em
    property int index: -1
    property var tile: ({})
    parent: Overlay.overlay
    modal: true
    anchors.centerIn: parent
    width: Math.min(parent.width - 2 * em, 30 * em)
    height: Math.min(parent.height - 2 * em, body.implicitHeight + 2 * em)
    padding: em
    background: Rectangle { radius: em; color: "#18202c"; border.color: "#334155" }

    function open(i, t) { index = i; tile = Object.assign({}, t); kindBox.currentIndex = kinds.indexOf(t.kind); visible = true }
    readonly property var kinds: ["value", "gauge", "switch", "slider", "text"]
    readonly property var colours: ["#38bdf8", "#0284c7", "#14b8a6", "#22c55e", "#f59e0b", "#ef4444", "#8b5cf6", "#64748b"]
    function num(t) { const v = parseFloat(t); return isNaN(v) ? NaN : v }

    Flickable {
        anchors.fill: parent
        contentHeight: body.implicitHeight
        clip: true
        ColumnLayout {
            id: body
            width: parent.width
            spacing: 0.5 * sheet.em
            Text { text: sheet.index < 0 ? qsTr("New tile") : qsTr("Tile"); color: "white"; font.bold: true; font.pixelSize: sheet.em * 1.2 }
            component Row_: RowLayout {
                property alias label: l.text
                Layout.fillWidth: true
                Text { id: l; color: "#94a3b8"; Layout.preferredWidth: 7 * sheet.em }
            }
            Row_ { label: qsTr("Kind")
                   ComboBox { id: kindBox; Layout.fillWidth: true; model: [qsTr("Value"), qsTr("Gauge"), qsTr("Switch"), qsTr("Slider"), qsTr("Text")] } }
            Row_ { label: qsTr("Title"); TextField { id: title; Layout.fillWidth: true; text: sheet.tile.title || "" } }
            Row_ { label: qsTr("Topic"); TextField { id: topic; Layout.fillWidth: true; text: sheet.tile.topic || ""; placeholderText: "home/living/temperature"; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
            Row_ { label: qsTr("Command topic"); visible: kindBox.currentIndex === 2 || kindBox.currentIndex === 3
                   TextField { id: command; Layout.fillWidth: true; text: sheet.tile.command || ""; placeholderText: qsTr("the same topic, or …/set"); inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
            Row_ { label: qsTr("JSON field"); TextField { id: field; Layout.fillWidth: true; text: sheet.tile.field || ""; placeholderText: qsTr("temperature, sensor.temp, values.0"); inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
            Row_ { label: qsTr("Unit"); TextField { id: unit; Layout.fillWidth: true; text: sheet.tile.unit || "" } }
            Row_ { label: qsTr("Range")
                   TextField { id: low; Layout.fillWidth: true; text: sheet.tile.low !== undefined ? sheet.tile.low : 0; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                   Text { text: qsTr("to"); color: "#94a3b8" }
                   TextField { id: high; Layout.fillWidth: true; text: sheet.tile.high !== undefined ? sheet.tile.high : 100; inputMethodHints: Qt.ImhFormattedNumbersOnly } }
            Row_ { label: qsTr("Alert above"); TextField { id: above; Layout.fillWidth: true; text: isNaN(sheet.tile.above) || sheet.tile.above === undefined ? "" : sheet.tile.above; placeholderText: qsTr("no limit"); inputMethodHints: Qt.ImhFormattedNumbersOnly } }
            Row_ { label: qsTr("Alert below"); TextField { id: below; Layout.fillWidth: true; text: isNaN(sheet.tile.below) || sheet.tile.below === undefined ? "" : sheet.tile.below; placeholderText: qsTr("no limit"); inputMethodHints: Qt.ImhFormattedNumbersOnly } }
            Row_ { label: qsTr("Colour")
                   Repeater { model: sheet.colours
                              Rectangle { required property string modelData; width: 1.6 * sheet.em; height: width; radius: width / 2; color: modelData
                                          border.width: sheet.tile.color === modelData ? 3 : 0; border.color: "white"
                                          TapHandler { onTapped: { const t = Object.assign({}, sheet.tile); t.color = modelData; sheet.tile = t } } } } }
            Flow {
                Layout.fillWidth: true
                spacing: 0.4 * sheet.em
                Button {
                    text: qsTr("Save"); highlighted: true; enabled: topic.text.trim() !== ""
                    onClicked: {
                        Hub.saveTile(sheet.index, { kind: sheet.kinds[kindBox.currentIndex], title: title.text.trim() || topic.text.trim(), topic: topic.text.trim(),
                                                    command: command.text.trim(), field: field.text.trim(), unit: unit.text, low: sheet.num(low.text) || 0,
                                                    high: isNaN(sheet.num(high.text)) ? 100 : sheet.num(high.text), color: sheet.tile.color || "#38bdf8",
                                                    above: sheet.num(above.text), below: sheet.num(below.text) })
                        sheet.close()
                    }
                }
                Button { text: qsTr("Cancel"); onClicked: sheet.close() }
                Button { visible: sheet.index > 0; text: qsTr("Move earlier"); onClicked: { Hub.moveTile(sheet.index, sheet.index - 1); sheet.close() } }
                Button { visible: sheet.index >= 0; text: qsTr("Remove"); onClicked: { Hub.removeTile(sheet.index); sheet.close() } }
            }
        }
    }
}
