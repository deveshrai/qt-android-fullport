// Warnings: official ones from NOAA's National Weather Service for US places, and everywhere,
// warnings worked out from the forecast.
import QtQuick
import QtQuick.Layouts
import "api.js" as Api

Rectangle {
    id: page
    required property real em
    required property var place
    required property var entry
    property bool official: true
    property var nws: []
    property string nwsNote: ""
    color: "#0b1220"
    readonly property var derived: entry && entry.fc ? Wx.derivedAlerts(entry.fc) : []

    function load() {
        nws = []
        nwsNote = ""
        if (!place || !official) return
        if (place.cc !== "US") { nwsNote = qsTr("Official alerts are for places in the US (NOAA)."); return }
        Api.get(Api.nwsAlertsUrl(place), (r, err) => {
            if (!r) { nwsNote = err; return }
            nws = (r.features || []).map(f => f.properties)
            if (nws.length === 0) nwsNote = qsTr("No official alerts in effect.")
        })
    }
    onPlaceChanged: load()
    onOfficialChanged: load()

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: col
            x: page.em; y: page.em
            width: Math.min(parent.width - 2 * page.em, 50 * page.em)
            spacing: 0.7 * page.em
            Text { text: qsTr("Alerts for %1").arg(page.place ? page.place.name : ""); color: "white"; font.bold: true; font.pixelSize: page.em * 1.3 }

            Text { text: qsTr("Official"); color: "#94a3b8"; font.bold: true; visible: page.official }
            Text { text: page.nwsNote; visible: page.nwsNote !== ""; color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            Repeater {
                model: page.nws
                Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: nwsCol.implicitHeight + page.em
                    radius: 0.6 * page.em
                    color: modelData.severity === "Extreme" || modelData.severity === "Severe" ? "#7f1d1d" : "#78350f"
                    ColumnLayout {
                        id: nwsCol
                        anchors.fill: parent
                        anchors.margins: 0.5 * page.em
                        Text { text: modelData.event; color: "white"; font.bold: true }
                        Text { text: modelData.headline || ""; color: "#fde68a"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                }
            }

            Text { text: qsTr("From the forecast"); color: "#94a3b8"; font.bold: true; Layout.topMargin: 0.5 * page.em }
            Text { visible: page.derived.length === 0; text: qsTr("Nothing to worry about in the next week."); color: "#94a3b8" }
            Repeater {
                model: page.derived
                Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: dCol.implicitHeight + page.em
                    radius: 0.6 * page.em
                    color: modelData.level >= 2 ? "#7f1d1d" : "#422006"
                    border.color: modelData.level >= 2 ? "#ef4444" : "#f59e0b"
                    ColumnLayout {
                        id: dCol
                        anchors.fill: parent
                        anchors.margins: 0.5 * page.em
                        Text { text: (modelData.level >= 2 ? "⚠ " : "") + modelData.title; color: "white"; font.bold: true }
                        Text { text: modelData.detail; color: "#e5e7eb"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                }
            }
        }
    }
}
