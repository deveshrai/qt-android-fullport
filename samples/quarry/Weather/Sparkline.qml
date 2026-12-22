// A line through values (and an optional second one), on a shared scale.
import QtQuick

Canvas {
    id: chart
    property var values: []
    property var second: []
    property color color: "#fbbf24"
    property color secondColor: "#60a5fa"
    property bool fill: true
    onValuesChanged: requestPaint()
    onSecondChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const all = values.concat(second).filter(v => v !== null && v !== undefined)
        if (all.length < 2) return
        const lo = Math.min(...all), hi = Math.max(...all), span = Math.max(1, hi - lo)
        const y = v => height * 0.9 - (v - lo) / span * height * 0.8
        const draw = (vals, col, filled) => {
            if (vals.length < 2) return
            const step = width / (vals.length - 1)
            ctx.beginPath()
            vals.forEach((v, i) => i ? ctx.lineTo(i * step, y(v)) : ctx.moveTo(0, y(v)))
            ctx.strokeStyle = col
            ctx.lineWidth = 2.5
            ctx.stroke()
            if (filled) {
                ctx.lineTo(width, height); ctx.lineTo(0, height); ctx.closePath()
                ctx.fillStyle = Qt.rgba(col.r, col.g, col.b, 0.15)
                ctx.fill()
            }
        }
        draw(values, chart.color, fill)
        draw(second, chart.secondColor, false)
    }
}
