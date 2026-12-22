// The elevation profile, linked to the map: drag along it and the point moves on the map,
// with its distance, height, time and heart rate.
import QtQuick
import TrackExplorer

Item {
    id: profile
    required property real em
    property int cursor: -1          // a track point index
    signal moved(int index)
    readonly property var rows: Library.profile
    readonly property real total: rows.length ? rows[rows.length - 1].d : 1
    readonly property var here: {
        if (cursor < 0 || !rows.length) return null
        let best = rows[0]
        for (const r of rows) if (Math.abs(r.i - cursor) < Math.abs(best.i - cursor)) best = r
        return best
    }

    Canvas {
        id: chart
        anchors.fill: parent
        anchors.topMargin: 1.6 * profile.em
        property var rows: profile.rows
        onRowsChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const r = rows.filter(x => !isNaN(x.ele))
            if (r.length < 2) return
            const lo = Math.min(...r.map(x => x.ele)), hi = Math.max(...r.map(x => x.ele)), span = Math.max(10, hi - lo)
            const x = d => d / profile.total * width
            const y = e => height - 2 - (e - lo) / span * (height - 6)
            ctx.beginPath()
            r.forEach((p, i) => i ? ctx.lineTo(x(p.d), y(p.ele)) : ctx.moveTo(x(p.d), y(p.ele)))
            ctx.lineTo(width, height); ctx.lineTo(0, height); ctx.closePath()
            const g = ctx.createLinearGradient(0, 0, 0, height)
            g.addColorStop(0, "rgba(234,88,12,0.45)"); g.addColorStop(1, "rgba(234,88,12,0.05)")
            ctx.fillStyle = g; ctx.fill()
            ctx.beginPath()
            r.forEach((p, i) => i ? ctx.lineTo(x(p.d), y(p.ele)) : ctx.moveTo(x(p.d), y(p.ele)))
            ctx.strokeStyle = "#ea580c"; ctx.lineWidth = 2; ctx.stroke()
            ctx.fillStyle = "#64748b"; ctx.font = Math.round(profile.em * 0.65) + "px sans-serif"
            ctx.fillText(Math.round(hi) + " m", 4, profile.em * 0.8); ctx.fillText(Math.round(lo) + " m", 4, height - 4)
        }
    }
    Rectangle {
        visible: profile.here !== null
        x: profile.here ? profile.here.d / profile.total * chart.width - 1 : 0
        y: chart.y
        width: 2
        height: chart.height
        color: "#0f172a"
    }
    Text {
        width: parent.width
        elide: Text.ElideRight
        color: "#0f172a"
        text: profile.here ? [Library.formatDistance(profile.here.d), isNaN(profile.here.ele) ? "" : Math.round(profile.here.ele) + " m",
                              profile.here.time > 0 ? new Date(profile.here.time * 1000).toISOString().substr(11, 8) : "",
                              profile.here.hr >= 0 ? profile.here.hr + " bpm" : ""].filter(s => s).join("  ·  ")
                           : qsTr("Drag along the profile to follow the track.")
    }
    MouseArea {
        anchors.fill: chart
        preventStealing: true
        function at(mx) { return Library.nearest(Math.max(0, Math.min(1, mx / width))) }
        onPressed: m => profile.moved(at(m.x))
        onPositionChanged: m => profile.moved(at(m.x))
    }
}
