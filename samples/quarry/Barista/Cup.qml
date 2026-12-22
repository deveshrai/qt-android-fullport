// A glass cup on its saucer, drawn in a 200×200 space: each layer between two fill levels
// follows the tapered walls and rounded gBottom; foam, cream and crema get soft waves; steam
// sways above while `steam` (0..1) is up.
import QtQuick

Canvas {
    id: cup
    property var layers: []   // [{from, to, color, wavy}], fill levels 0..1
    property real steam: 0
    property real phase: 0    // moves the waves and the steam
    property bool saucer: true

    onLayersChanged: requestPaint()
    onSteamChanged: requestPaint()
    onPhaseChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    readonly property real gTop: 66
    readonly property real gBottom: 164
    readonly property real gTopL: 46
    readonly property real gTopR: 154
    readonly property real gBotL: 62
    readonly property real gBotR: 138
    readonly property real gCorner: 16

    function levelY(f) { return gBottom - Math.max(0, Math.min(1, f)) * (gBottom - gTop - 6) }
    function walls(y) {
        const t = (y - gTop) / (gBottom - gTop)
        return [gTopL + (gBotL - gTopL) * t, gTopR + (gBotR - gTopR) * t]
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const s = Math.min(width, height) / 200
        ctx.translate((width - 200 * s) / 2, (height - 200 * s) / 2)
        ctx.scale(s, s)

        if (saucer) {
            ctx.fillStyle = "#e7e1da"
            ctx.beginPath(); ctx.ellipse(20, 158, 160, 22); ctx.fill()
            ctx.fillStyle = "#f5f1ec"
            ctx.beginPath(); ctx.ellipse(30, 156, 140, 15); ctx.fill()
        }
        // The handle.
        ctx.strokeStyle = "rgba(255,255,255,0.85)"
        ctx.lineWidth = 9
        ctx.beginPath(); ctx.arc(155, 104, 20, -1.2, 1.25); ctx.stroke()
        ctx.strokeStyle = "rgba(120,110,100,0.35)"
        ctx.lineWidth = 2
        ctx.beginPath(); ctx.arc(155, 104, 24, -1.2, 1.25); ctx.stroke()

        // The glass's inside.
        ctx.fillStyle = "rgba(255,255,255,0.55)"
        outline(ctx); ctx.fill()

        for (const l of layers) {
            const y0 = levelY(l.from), y1 = levelY(l.to)
            if (y0 - y1 < 0.3) continue
            const [l0, r0] = walls(y0), [l1, r1] = walls(y1)
            const c = Math.min(gCorner, y0 - y1)
            ctx.beginPath()
            if (l.from <= 0) {
                ctx.moveTo(l0 + gCorner, y0)
                ctx.quadraticCurveTo(l0, y0, l0 + 1.5 * c / gCorner, y0 - c)
            } else {
                ctx.moveTo(l0, y0)
            }
            ctx.lineTo(l1, y1)
            if (l.wavy) {
                const bumps = 6, w = (r1 - l1) / bumps
                for (let i = 0; i < bumps; ++i) {
                    const x0 = l1 + w * i
                    const up = 2.2 + Math.sin(phase + i * 1.3)
                    ctx.quadraticCurveTo(x0 + w / 2, y1 - up * 2, x0 + w, y1)
                }
            } else {
                ctx.lineTo(r1, y1)
            }
            if (l.from <= 0) {
                ctx.lineTo(r0 - 1.5 * c / gCorner, y0 - c)
                ctx.quadraticCurveTo(r0, y0, r0 - gCorner, y0)
            } else {
                ctx.lineTo(r0, y0)
            }
            ctx.closePath()
            ctx.fillStyle = l.color
            ctx.fill()
        }

        // The glass itself: its outline and a highlight.
        ctx.strokeStyle = "rgba(90,80,70,0.55)"
        ctx.lineWidth = 2.5
        outline(ctx); ctx.stroke()
        ctx.strokeStyle = "rgba(255,255,255,0.7)"
        ctx.lineWidth = 3
        ctx.beginPath(); ctx.moveTo(56, 78); ctx.lineTo(66, 146); ctx.stroke()

        // Steam: three wisps that sway and fade.
        if (steam > 0.01) {
            for (let i = 0; i < 3; ++i) {
                const x = 78 + i * 22
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.55 * steam)
                ctx.lineWidth = 4
                ctx.beginPath()
                ctx.moveTo(x, 58)
                const sway = Math.sin(phase * 0.7 + i) * 7
                ctx.bezierCurveTo(x + sway, 44, x - sway, 30, x + sway * 0.6, 12 + 6 * (1 - steam))
                ctx.stroke()
            }
        }
    }

    function outline(ctx) {
        ctx.beginPath()
        ctx.moveTo(gTopL, gTop)
        ctx.lineTo(gBotL, gBottom - gCorner)
        ctx.quadraticCurveTo(gBotL + 1, gBottom, gBotL + gCorner, gBottom)
        ctx.lineTo(gBotR - gCorner, gBottom)
        ctx.quadraticCurveTo(gBotR - 1, gBottom, gBotR, gBottom - gCorner)
        ctx.lineTo(gTopR, gTop)
    }
}
