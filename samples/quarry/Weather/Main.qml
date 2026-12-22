// The window: saved places (a sidebar on a wide screen, a page on a phone) and the pages.
// Forecasts are fetched in the background and kept, so the app opens with the last one.
import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "api.js" as Api

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("Weather")
    color: "#0b1220"
    palette.window: "#0b1220"
    palette.windowText: "#e5e7eb"
    palette.base: "#111827"
    palette.alternateBase: "#162033"
    palette.text: "#e5e7eb"
    palette.button: "#1f2937"
    palette.buttonText: "#e5e7eb"
    palette.highlight: "#38bdf8"
    palette.highlightedText: "#0b1220"
    palette.placeholderText: "#64748b"
    palette.mid: "#334155"
    palette.midlight: "#475569"
    palette.dark: "#0f172a"
    palette.light: "#475569"
    palette.shadow: "#000000"
    palette.toolTipBase: "#1f2937"
    palette.toolTipText: "#e5e7eb"
    palette.brightText: "white"
    palette.link: "#38bdf8"

    property string startPage: ""
    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 44 * em

    Settings {
        id: saved
        property string places: ""
        property string cache: "{}"
        property int tempUnit: 0
        property int windUnit: 0
        property int pressureUnit: 0
        property int refreshMinutes: 15
        property bool officialAlerts: true
        property string airports: "KJFK EGLL LPPT"
    }
    Binding { target: Wx; property: "tempUnit"; value: saved.tempUnit }
    Binding { target: Wx; property: "windUnit"; value: saved.windUnit }
    Binding { target: Wx; property: "pressureUnit"; value: saved.pressureUnit }

    property var places: []
    property int current: 0
    property var data: ({})        // place id → {fc, air, fetched}
    property string error: ""
    readonly property var place: places[current] || null
    readonly property var entry: place ? data[place.id] || null : null
    property int pageIndex: 0       // index into pages
    readonly property var pages: [qsTr("Overview"), qsTr("Alerts"), qsTr("Radar"), qsTr("Airports"), qsTr("History"), qsTr("Settings")]
    property bool showPlaces: false // on a phone: the places page instead

    function save() {
        saved.places = JSON.stringify(places)
        saved.cache = JSON.stringify(data)
    }
    function refresh(p) {
        Api.get(Api.forecastUrl(p), (fc, err) => {
            if (!fc) { error = err; return }
            error = ""
            const d = Object.assign({}, data)
            d[p.id] = Object.assign({}, d[p.id] || {}, { fc: fc, fetched: Date.now() })
            data = d
            save()
        })
        Api.get(Api.airUrl(p), (air, err) => {
            if (!air) return
            const d = Object.assign({}, data)
            d[p.id] = Object.assign({}, d[p.id] || {}, { air: air })
            data = d
        })
    }
    function refreshAll() { for (const p of places) refresh(p) }
    function addPlace(r) {
        const p = { id: r.id || (r.latitude + "," + r.longitude), name: r.name, region: [r.admin1, r.country].filter(x => x).join(", "),
                    cc: r.country_code || "", lat: r.latitude, lon: r.longitude }
        if (!places.some(x => x.id === p.id)) places = places.concat([p])
        current = places.findIndex(x => x.id === p.id)
        save()
        refresh(p)
        showPlaces = false
    }
    function removePlace(i) {
        const list = places.slice(); list.splice(i, 1); places = list
        current = Math.max(0, Math.min(current, places.length - 1))
        save()
    }
    function age(ms) {
        const m = Math.round((Date.now() - ms) / 60000)
        return m < 1 ? qsTr("just now") : m < 60 ? qsTr("%1 min ago").arg(m) : qsTr("%1 h ago").arg(Math.round(m / 60))
    }

    Component.onCompleted: {
        try { places = JSON.parse(saved.places || "[]") } catch (e) { places = [] }
        try { data = JSON.parse(saved.cache || "{}") } catch (e) { data = {} }
        if (places.length === 0)
            places = [{ id: "lisbon", name: "Lisbon", region: "Lisbon, Portugal", cc: "PT", lat: 38.7223, lon: -9.1393 },
                      { id: "nyc", name: "New York", region: "New York, United States", cc: "US", lat: 40.7128, lon: -74.0060 },
                      { id: "tokyo", name: "Tokyo", region: "Tokyo, Japan", cc: "JP", lat: 35.6895, lon: 139.6917 }]
        const i = pages.findIndex(x => x.toLowerCase() === startPage.toLowerCase())
        if (i >= 0) pageIndex = i
        refreshAll()
    }
    Timer { interval: saved.refreshMinutes * 60000; repeat: true; running: true; onTriggered: window.refreshAll() }

    // A place in the list: its temperature, sky and local time.
    component PlaceRow: Rectangle {
        id: row
        required property var modelData
        required property int index
        readonly property var fc: (window.data[modelData.id] || {}).fc
        readonly property var kind: fc ? Wx.describe(fc.current.weather_code, fc.current.is_day) : [4, ""]
        width: ListView.view ? ListView.view.width : 0
        height: 3.4 * window.em
        radius: 0.5 * window.em
        color: index === window.current ? "#1e293b" : "transparent"
        RowLayout {
            anchors.fill: parent
            anchors.margins: 0.5 * window.em
            Text { text: Wx.icon(row.kind[0]); font.pixelSize: window.em * 1.4 }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text { text: row.modelData.name; color: "#f1f5f9"; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                Text { text: row.fc ? row.kind[1] + " · " + Qt.formatTime(Wx.date(row.fc.current.time), "HH:mm") : row.modelData.region; color: "#94a3b8"; font.pixelSize: window.em * 0.7; elide: Text.ElideRight; Layout.fillWidth: true }
            }
            Text { text: row.fc ? Wx.t(row.fc.current.temperature_2m) : "–"; color: "white"; font.pixelSize: window.em * 1.3 }
            Text { text: "×"; color: "#64748b"; font.pixelSize: window.em * 1.2; TapHandler { onTapped: window.removePlace(row.index) } }
        }
        TapHandler { onTapped: { window.current = row.index; window.showPlaces = false } }
    }

    component PlacesPane: ColumnLayout {
        spacing: 0.5 * window.em
        TextField {
            id: search
            Layout.fillWidth: true
            placeholderText: qsTr("Add a city…")
            onAccepted: Api.get(Api.geocodeUrl(text), (r, err) => { results.model = r && r.results ? r.results : []; if (!r) window.error = err })
        }
        ListView {
            id: results
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 14 * window.em)
            visible: count > 0
            clip: true
            model: []
            delegate: ItemDelegate {
                required property var modelData
                width: ListView.view.width
                text: modelData.name + " · " + [modelData.admin1, modelData.country].filter(x => x).join(", ")
                onClicked: { window.addPlace(modelData); results.model = []; search.text = "" }
            }
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: window.places
            spacing: 0.2 * window.em
            delegate: PlaceRow {}
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            visible: window.wide
            Layout.preferredWidth: 17 * window.em
            Layout.fillHeight: true
            color: "#0f172a"
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 0.8 * window.em
                Text { text: qsTr("Weather"); color: "white"; font.bold: true; font.pixelSize: window.em * 1.3 }
                PlacesPane { Layout.fillWidth: true; Layout.fillHeight: true }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Pages: tabs along the top (scrolling on a phone, with Places first).
            TabBar {
                id: tabs
                Layout.fillWidth: true
                background: Rectangle { color: "#0f172a" }
                currentIndex: window.showPlaces ? 0 : window.pageIndex + (window.wide ? 0 : 1)
                Repeater {
                    model: (window.wide ? [] : [qsTr("Places")]).concat(window.pages)
                    TabButton {
                        id: tab
                        required property string modelData
                        required property int index
                        text: modelData
                        width: implicitWidth + window.em
                        onClicked: {
                            if (!window.wide && index === 0) window.showPlaces = true
                            else { window.showPlaces = false; window.pageIndex = index - (window.wide ? 0 : 1) }
                        }
                        contentItem: Text { text: tab.text; color: tab.checked ? "white" : "#94a3b8"; font.weight: tab.checked ? Font.DemiBold : Font.Normal; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { color: "transparent"; Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 3; color: tab.checked ? "#38bdf8" : "transparent" } }
                    }
                }
            }

            Rectangle {
                visible: window.error !== ""
                Layout.fillWidth: true
                implicitHeight: errText.implicitHeight + 0.6 * window.em
                color: "#7f1d1d"
                Text { id: errText; anchors.centerIn: parent; width: parent.width - window.em; wrapMode: Text.Wrap; color: "white"
                       text: window.error + (window.entry && window.entry.fetched ? " · " + qsTr("showing the forecast from %1").arg(window.age(window.entry.fetched)) : "") }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: window.showPlaces ? 6 : window.pageIndex
                OverviewPage { em: window.em; place: window.place; entry: window.entry; ageText: window.entry ? window.age(window.entry.fetched) : "" }
                AlertsPage { em: window.em; place: window.place; entry: window.entry; official: saved.officialAlerts }
                RadarPage { em: window.em; place: window.place; active: window.pageIndex === 2 && !window.showPlaces }
                AirportsPage { em: window.em; ids: saved.airports; onIdsEdited: v => saved.airports = v }
                HistoryPage { em: window.em; place: window.place; entry: window.entry; active: window.pageIndex === 4 && !window.showPlaces }
                SettingsPage { em: window.em; settings: saved }
                PlacesPane { Layout.margins: window.em }
            }
        }
    }
}
