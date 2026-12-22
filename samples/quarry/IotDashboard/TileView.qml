// One tile: a value with its recent history, a gauge, a switch, a slider, or text.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

Rectangle {
    id: tile
    required property var data_
    required property int index
    required property real em
    signal edit
    readonly property string kind: data_.kind
    readonly property bool hasValue: data_.value !== undefined
    readonly property real value: hasValue ? data_.value : 0
    readonly property color accent: data_.color || "#38bdf8"
    readonly property bool alerting: (data_.alert || "") !== ""
    implicitHeight: 9.5 * em
    radius: 0.9 * em
    color: "#18202c"
    border.color: alerting ? "#ef4444" : "#232e3e"
    border.width: alerting ? 2 : 1

    function fmt(v) { return Math.abs(v) >= 100 ? Math.round(v).toString() : v.toFixed(1) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0.9 * tile.em
        spacing: 0.3 * tile.em
        RowLayout {
            Layout.fillWidth: true
            Rectangle { width: 0.5 * tile.em; height: width; radius: width / 2; color: tile.accent }
            Text { text: tile.data_.title; color: "#cbd5e1"; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
            Text { text: "✏️"; font.pixelSize: tile.em * 0.9; TapHandler { onTapped: tile.edit() } }
        }
        Text { visible: tile.alerting; text: tile.data_.alert || ""; color: "#fca5a5"; font.pixelSize: tile.em * 0.75; elide: Text.ElideRight; Layout.fillWidth: true }

        // Value: the number and a sparkline.
        Text { visible: tile.kind === "value"; color: "white"; font.pixelSize: tile.em * 2; font.weight: Font.DemiBold
               text: tile.hasValue ? tile.fmt(tile.value) + " " + tile.data_.unit : "–" }
        Canvas {
            id: spark
            visible: tile.kind === "value"
            Layout.fillWidth: true
            Layout.fillHeight: true
            property var history: tile.data_.history || []
            onHistoryChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const h = history
                if (h.length < 2) return
                const lo = Math.min(...h), hi = Math.max(...h), span = Math.max(hi - lo, 1e-6)
                ctx.beginPath()
                h.forEach((v, i) => { const x = width * i / (h.length - 1), y = height - 2 - (v - lo) / span * (height - 4); i ? ctx.lineTo(x, y) : ctx.moveTo(x, y) })
                ctx.strokeStyle = tile.accent; ctx.lineWidth = 2; ctx.stroke()
                ctx.lineTo(width, height); ctx.lineTo(0, height); ctx.closePath()
                ctx.fillStyle = Qt.rgba(tile.accent.r, tile.accent.g, tile.accent.b, 0.15); ctx.fill()
            }
        }

        // Gauge: an arc from low to high.
        Canvas {
            id: gauge
            visible: tile.kind === "gauge"
            Layout.fillWidth: true
            Layout.fillHeight: true
            property real f: Math.max(0, Math.min(1, (tile.value - tile.data_.low) / Math.max(1e-6, tile.data_.high - tile.data_.low)))
            onFChanged: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const r = Math.min(width / 2, height) - 0.6 * tile.em, cx = width / 2, cy = height - 0.2 * tile.em
                ctx.lineWidth = 0.7 * tile.em; ctx.lineCap = "round"
                ctx.strokeStyle = "#263244"; ctx.beginPath(); ctx.arc(cx, cy, r, Math.PI, 2 * Math.PI); ctx.stroke()
                ctx.strokeStyle = tile.accent; ctx.beginPath(); ctx.arc(cx, cy, r, Math.PI, Math.PI + f * Math.PI); ctx.stroke()
            }
            Text { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; color: "white"; font.pixelSize: tile.em * 1.4; font.weight: Font.DemiBold
                   text: tile.hasValue ? tile.fmt(tile.value) + " " + tile.data_.unit : "–" }
        }

        // Switch.
        RowLayout {
            visible: tile.kind === "switch"
            Layout.fillHeight: true
            Text { text: tile.hasValue ? (tile.value ? qsTr("On") : qsTr("Off")) : "–"; color: "white"; font.pixelSize: tile.em * 2; font.weight: Font.DemiBold; Layout.fillWidth: true }
            Switch { palette.window: "white"; palette.light: "#e2e8f0"; checked: tile.value > 0; onToggled: Hub.command(tile.index, checked); scale: 1.3 }
        }

        // Slider.
        ColumnLayout {
            visible: tile.kind === "slider"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Text { text: tile.hasValue ? Math.round(slider.pressed ? slider.value : tile.value) + " " + tile.data_.unit : "–"; color: "white"; font.pixelSize: tile.em * 2; font.weight: Font.DemiBold }
            Slider {
                id: slider
                palette.window: "white"
                palette.light: "#e2e8f0"
                Layout.fillWidth: true
                from: tile.data_.low; to: tile.data_.high; stepSize: 1
                value: tile.value
                onPressedChanged: if (!pressed) Hub.command(tile.index, value)
            }
        }

        // Text.
        Text { visible: tile.kind === "text"; text: tile.data_.text || "–"; color: "white"; font.pixelSize: tile.em * 1.6; font.weight: Font.DemiBold
               wrapMode: Text.Wrap; Layout.fillWidth: true; Layout.fillHeight: true; maximumLineCount: 3; elide: Text.ElideRight }

        Text { text: tile.data_.topic; color: "#475569"; font.pixelSize: tile.em * 0.65; elide: Text.ElideMiddle; Layout.fillWidth: true }
    }
}
