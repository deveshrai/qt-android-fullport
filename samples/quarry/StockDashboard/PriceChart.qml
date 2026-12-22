// Closing prices with the area under the line filled, and the prices at the sides.
import QtQuick

Canvas {
    id: chart
    property var bars: []
    property real em: 16
    readonly property bool rising: bars.length < 2 || bars[bars.length - 1].close >= bars[0].close
    onBarsChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        if (bars.length < 2) return
        const closes = bars.map(b => b.close)
        const lo = Math.min(...closes), hi = Math.max(...closes), span = Math.max(hi - lo, 1e-6)
        const axis = 4.2 * em, h = height - 1.6 * em, top = 0.5 * em
        const x = i => (width - axis) * i / (closes.length - 1)
        const y = v => top + (h - top) - (v - lo) / span * (h - top)
        const line = rising ? "#22c55e" : "#ef4444"
        ctx.font = Math.round(em * 0.7) + "px sans-serif"
        for (let k = 0; k <= 4; ++k) {
            const yy = top + (h - top) * k / 4
            ctx.strokeStyle = "rgba(148,163,184,0.12)"
            ctx.lineWidth = 1
            ctx.beginPath(); ctx.moveTo(0, yy); ctx.lineTo(width - axis, yy); ctx.stroke()
            ctx.fillStyle = "#64748b"
            ctx.fillText((hi - span * k / 4).toFixed(2), width - axis + 0.4 * em, yy + 0.25 * em)
        }
        ctx.beginPath()
        closes.forEach((c, i) => i ? ctx.lineTo(x(i), y(c)) : ctx.moveTo(x(i), y(c)))
        const g = ctx.createLinearGradient(0, top, 0, h)
        g.addColorStop(0, rising ? "rgba(34,197,94,0.35)" : "rgba(239,68,68,0.35)")
        g.addColorStop(1, "rgba(0,0,0,0)")
        ctx.strokeStyle = line
        ctx.lineWidth = 2
        ctx.stroke()
        ctx.lineTo(x(closes.length - 1), h); ctx.lineTo(0, h); ctx.closePath()
        ctx.fillStyle = g
        ctx.fill()
        ctx.fillStyle = "#64748b"
        for (const i of [0, Math.floor(closes.length / 2), closes.length - 1]) {
            const label = Qt.formatDate(new Date(bars[i].time), "d MMM yy")
            const w = ctx.measureText(label).width
            ctx.fillText(label, Math.min(Math.max(0, x(i) - w / 2), width - axis - w), height - 0.3 * em)
        }
    }
}
