// Airports: METARs from aviationweather.gov, decoded, with the raw report and the TAF.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "api.js" as Api

Rectangle {
    id: page
    required property real em
    property string ids: ""
    signal idsEdited(string ids)
    property var metars: []
    property var tafs: ({})
    property string note: ""
    property bool loaded: false
    color: "#0b1220"

    function load() {
        const list = ids.toUpperCase().split(/[\s,]+/).filter(x => x).join(",")
        if (!list) return
        note = qsTr("Loading…")
        Api.get(Api.metarUrl(list), (r, err) => { metars = r || []; note = r ? (r.length ? "" : qsTr("No reports for those airports.")) : err; loaded = true })
        Api.get(Api.tafUrl(list), (r) => { const m = {}; for (const t of (r || [])) m[t.icaoId] = t.rawTAF; tafs = m })
    }
    onVisibleChanged: if (visible && !loaded) load()

    // VFR, MVFR, IFR, LIFR from ceiling (ft) and visibility (statute miles).
    function category(m) {
        if (m.fltCat) return m.fltCat
        const ceil = Math.min(...(m.clouds || []).filter(c => c.cover === "BKN" || c.cover === "OVC").map(c => c.base).concat([99999]))
        const vis = parseFloat(String(m.visib).replace("+", "")) || 10
        if (ceil < 500 || vis < 1) return "LIFR"
        if (ceil < 1000 || vis < 3) return "IFR"
        if (ceil <= 3000 || vis <= 5) return "MVFR"
        return "VFR"
    }
    function catColor(c) { return ({ VFR: "#22c55e", MVFR: "#3b82f6", IFR: "#ef4444", LIFR: "#d946ef" })[c] || "#64748b" }

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: col
            x: page.em; y: page.em
            width: Math.min(parent.width - 2 * page.em, 50 * page.em)
            spacing: 0.7 * page.em
            Text { text: qsTr("Airports"); color: "white"; font.bold: true; font.pixelSize: page.em * 1.3 }
            RowLayout {
                Layout.fillWidth: true
                TextField { id: field; Layout.fillWidth: true; text: page.ids; placeholderText: qsTr("ICAO codes, e.g. KJFK EGLL"); onAccepted: { page.idsEdited(text); page.ids = text; page.load() } }
                Button { text: qsTr("Get reports"); onClicked: field.accepted() }
            }
            Text { text: page.note; visible: page.note !== ""; color: "#94a3b8" }
            Repeater {
                model: page.metars
                Rectangle {
                    required property var modelData
                    readonly property string cat: page.category(modelData)
                    Layout.fillWidth: true
                    implicitHeight: mCol.implicitHeight + page.em
                    radius: 0.6 * page.em
                    color: "#111827"
                    border.color: "#1f2937"
                    ColumnLayout {
                        id: mCol
                        anchors.fill: parent
                        anchors.margins: 0.6 * page.em
                        spacing: 0.3 * page.em
                        RowLayout {
                            Text { text: modelData.icaoId; color: "white"; font.bold: true; font.pixelSize: page.em * 1.1 }
                            Text { text: modelData.name || ""; color: "#94a3b8"; elide: Text.ElideRight; Layout.fillWidth: true }
                            Rectangle { radius: 0.3 * page.em; color: catColor(parent.parent.parent.cat); implicitWidth: catText.implicitWidth + page.em; implicitHeight: catText.implicitHeight + 0.3 * page.em
                                Text { id: catText; anchors.centerIn: parent; text: parent.parent.parent.parent.cat; color: "white"; font.bold: true } }
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: page.em
                            Text { color: "#e5e7eb"; text: qsTr("Wind %1° %2 kt%3").arg(modelData.wdir).arg(modelData.wspd).arg(modelData.wgst ? qsTr(", gusts %1").arg(modelData.wgst) : "") }
                            Text { color: "#e5e7eb"; text: qsTr("Visibility %1 sm").arg(modelData.visib) }
                            Text { color: "#e5e7eb"; text: qsTr("Temp %1 · dew %2").arg(Wx.t(modelData.temp)).arg(Wx.t(modelData.dewp)) }
                            Text { color: "#e5e7eb"; text: modelData.altim ? qsTr("Altimeter %1").arg(Wx.pressure(modelData.altim)) : "" }
                            Text { color: "#e5e7eb"; text: (modelData.clouds || []).map(c => c.cover + (c.base ? " " + c.base + " ft" : "")).join(", ") }
                        }
                        Text { text: modelData.rawOb; color: "#94a3b8"; font.family: "monospace"; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true; font.pixelSize: page.em * 0.75 }
                        Text { visible: !!page.tafs[modelData.icaoId]; text: page.tafs[modelData.icaoId] || ""; color: "#64748b"; font.family: "monospace"; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true; font.pixelSize: page.em * 0.7 }
                    }
                }
            }
        }
    }
}
