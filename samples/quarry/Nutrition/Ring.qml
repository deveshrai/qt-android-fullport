// The calorie ring: eaten against the goal, amber past it.
import QtQuick

Canvas {
    id: ring
    property real value: 0
    property real goal: 2000
    property real em: 16
    onValueChanged: requestPaint()
    onGoalChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const r = Math.min(width, height) / 2 - 0.6 * em, cx = width / 2, cy = height / 2
        ctx.lineWidth = 0.9 * em
        ctx.lineCap = "round"
        ctx.strokeStyle = "#e7efe9"
        ctx.beginPath(); ctx.arc(cx, cy, r, 0, 2 * Math.PI); ctx.stroke()
        const f = Math.min(1, value / Math.max(1, goal))
        if (f > 0) {
            ctx.strokeStyle = value > goal * 1.05 ? "#f59e0b" : "#16a34a"
            ctx.beginPath(); ctx.arc(cx, cy, r, -Math.PI / 2, -Math.PI / 2 + f * 2 * Math.PI); ctx.stroke()
        }
    }
    Column {
        anchors.centerIn: parent
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: Math.round(ring.value); font.pixelSize: ring.em * 1.8; font.bold: true; color: "#1f2d27" }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("of %1 kcal").arg(Math.round(ring.goal)); color: "#6b7c73"; font.pixelSize: ring.em * 0.75 }
    }
}
