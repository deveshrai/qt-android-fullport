// History: today's high and low against the same date in each of the last 20 years, the
// records, and the last 30 days against the usual for each date (Open-Meteo's archive).
import QtQuick
import QtQuick.Layouts
import "api.js" as Api

Rectangle {
    id: page
    required property real em
    required property var place
    required property var entry
    property bool active: false
    property var archive: null
    property string loadedFor: ""
    property string note: ""
    color: "#0b1220"

    function iso(d) { return Qt.formatDate(d, "yyyy-MM-dd") }
    function load() {
        if (!place || loadedFor === place.id) return
        loadedFor = place.id
        archive = null
        note = qsTr("Loading 20 years…")
        const today = new Date()
        const start = new Date(today.getFullYear() - 20, today.getMonth(), today.getDate())
        const end = new Date(today.getTime() - 6 * 86400000) // the archive runs a few days behind
        Api.get(Api.archiveUrl(place, iso(start), iso(end)), (r, err) => { archive = r ? r.daily : null; note = r ? "" : err })
    }
    onActiveChanged: if (active) load()
    onPlaceChanged: if (active) load()

    // The same month and day in past years, and the usual high and low for a date.
    readonly property var years: {
        if (!archive) return []
        const md = iso(new Date()).slice(5)
        const out = []
        archive.time.forEach((t, i) => { if (t.slice(5) === md && archive.temperature_2m_max[i] !== null) out.push({ year: t.slice(0, 4), hi: archive.temperature_2m_max[i], lo: archive.temperature_2m_min[i] }) })
        return out
    }
    function usual(md) {
        const his = [], los = []
        archive.time.forEach((t, i) => { if (t.slice(5) === md && archive.temperature_2m_max[i] !== null) { his.push(archive.temperature_2m_max[i]); los.push(archive.temperature_2m_min[i]) } })
        const avg = a => a.reduce((s, v) => s + v, 0) / Math.max(1, a.length)
        return { hi: avg(his), lo: avg(los) }
    }
    readonly property var last30: {
        if (!archive) return { actual: [], normal: [] }
        const n = archive.time.length, actual = [], normal = []
        for (let i = Math.max(0, n - 30); i < n; ++i) {
            if (archive.temperature_2m_max[i] === null) continue
            actual.push(archive.temperature_2m_max[i])
            normal.push(usual(archive.time[i].slice(5)).hi)
        }
        return { actual: actual, normal: normal }
    }
    readonly property var todayHiLo: entry && entry.fc ? { hi: entry.fc.daily.temperature_2m_max[0], lo: entry.fc.daily.temperature_2m_min[0] } : null

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: col
            x: page.em; y: page.em
            width: Math.min(parent.width - 2 * page.em, 56 * page.em)
            spacing: 0.8 * page.em
            Text { text: qsTr("History for %1").arg(page.place ? page.place.name : ""); color: "white"; font.bold: true; font.pixelSize: page.em * 1.3 }
            Text { text: page.note; visible: page.note !== ""; color: "#94a3b8" }

            Panel {
                em: page.em
                Layout.fillWidth: true
                visible: page.years.length > 0
                title: qsTr("%1, year by year").arg(Qt.formatDate(new Date(), "d MMMM"))
                readonly property real lo: Math.min(...page.years.map(y => y.lo).concat(page.todayHiLo ? [page.todayHiLo.lo] : []))
                readonly property real hi: Math.max(...page.years.map(y => y.hi).concat(page.todayHiLo ? [page.todayHiLo.hi] : []))
                id: yearsPanel
                Repeater {
                    model: page.years.concat(page.todayHiLo ? [{ year: qsTr("Today"), hi: page.todayHiLo.hi, lo: page.todayHiLo.lo }] : [])
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text { text: modelData.year; color: modelData.year === qsTr("Today") ? "#38bdf8" : "#94a3b8"; Layout.preferredWidth: 3.5 * page.em; font.pixelSize: page.em * 0.75 }
                        Item {
                            Layout.fillWidth: true
                            height: 0.6 * page.em
                            readonly property real span: Math.max(1, yearsPanel.hi - yearsPanel.lo)
                            Rectangle {
                                x: parent.width * (modelData.lo - yearsPanel.lo) / parent.span
                                width: Math.max(4, parent.width * (modelData.hi - modelData.lo) / parent.span)
                                height: parent.height; radius: height / 2
                                color: modelData.year === qsTr("Today") ? "#38bdf8" : "#475569"
                            }
                        }
                        Text { text: Wx.t(modelData.lo) + " / " + Wx.t(modelData.hi); color: "#e5e7eb"; Layout.preferredWidth: 5 * page.em; font.pixelSize: page.em * 0.75 }
                    }
                }
                Text {
                    readonly property var warmest: page.years.length ? page.years.reduce((a, b) => b.hi > a.hi ? b : a) : null
                    readonly property var coldest: page.years.length ? page.years.reduce((a, b) => b.lo < a.lo ? b : a) : null
                    text: warmest ? qsTr("Records: highest %1 in %2, lowest %3 in %4").arg(Wx.t(warmest.hi)).arg(warmest.year).arg(Wx.t(coldest.lo)).arg(coldest.year) : ""
                    color: "#fbbf24"; wrapMode: Text.Wrap; Layout.fillWidth: true
                }
            }

            Panel {
                em: page.em
                Layout.fillWidth: true
                visible: page.last30.actual.length > 1
                title: qsTr("Last 30 days: highs against the usual")
                Sparkline { Layout.fillWidth: true; Layout.preferredHeight: 7 * page.em; values: page.last30.actual; second: page.last30.normal; color: "#fbbf24"; secondColor: "#60a5fa" }
                Text { text: qsTr("Yellow: the day's high · Blue: the usual for that date (20-year average)"); color: "#94a3b8"; font.pixelSize: page.em * 0.7 }
            }
        }
    }
}
