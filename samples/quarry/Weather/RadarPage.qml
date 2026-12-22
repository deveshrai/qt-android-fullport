// Radar: the last two hours of precipitation (RainViewer) over a darkened OpenStreetMap map,
// animated, with a slider to scrub and buttons to zoom.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "api.js" as Api

Rectangle {
    id: page
    required property real em
    required property var place
    property bool active: false
    property int zoom: 6
    property var frames: []
    property string host: ""
    property int frame: 0
    property string note: ""
    color: "#0b1220"

    // The tile a longitude/latitude falls in at this zoom, with the position inside it.
    function tileOf(lat, lon, z) {
        const n = Math.pow(2, z)
        const x = (lon + 180) / 360 * n
        const r = lat * Math.PI / 180
        const y = (1 - Math.log(Math.tan(r) + 1 / Math.cos(r)) / Math.PI) / 2 * n
        return { x: Math.floor(x), y: Math.floor(y), fx: x - Math.floor(x), fy: y - Math.floor(y) }
    }
    readonly property var centre: place ? tileOf(place.lat, place.lon, zoom) : ({ x: 0, y: 0, fx: 0, fy: 0 })
    readonly property real tile: 256

    function load() {
        Api.get(Api.radarIndexUrl, (r, err) => {
            if (!r) { note = err; return }
            host = r.host
            frames = (r.radar && r.radar.past) || []
            frame = Math.max(0, frames.length - 1)
            note = ""
        })
    }
    onActiveChanged: if (active && frames.length === 0) load()

    Item {
        id: map
        anchors.fill: parent
        clip: true
        // 5 × 5 tiles around the place; the place sits in the middle of the view.
        Repeater {
            model: 25
            Item {
                required property int index
                readonly property int dx: index % 5 - 2
                readonly property int dy: Math.floor(index / 5) - 2
                readonly property int n: Math.pow(2, page.zoom)
                readonly property int tx: ((page.centre.x + dx) % n + n) % n
                readonly property int ty: page.centre.y + dy
                visible: ty >= 0 && ty < n
                x: map.width / 2 + (dx - page.centre.fx) * page.tile
                y: map.height / 2 + (dy - page.centre.fy) * page.tile
                width: page.tile
                height: page.tile
                Image {
                    anchors.fill: parent
                    source: page.active && parent.visible ? "https://tile.openstreetmap.org/" + page.zoom + "/" + parent.tx + "/" + parent.ty + ".png" : ""
                    asynchronous: true
                    cache: true
                }
                Rectangle { anchors.fill: parent; color: "#0b1220"; opacity: 0.55 } // darkened map
                Image {
                    anchors.fill: parent
                    opacity: 0.85
                    asynchronous: true
                    source: page.active && parent.visible && page.frames.length
                            ? page.host + page.frames[page.frame].path + "/256/" + page.zoom + "/" + parent.tx + "/" + parent.ty + "/2/1_1.png" : ""
                }
            }
        }
        Rectangle { // the place
            x: map.width / 2 - width / 2; y: map.height / 2 - height / 2
            width: 0.8 * page.em; height: width; radius: width / 2
            color: "#38bdf8"; border.color: "white"; border.width: 2
        }
        Text { anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 4; text: "© OpenStreetMap contributors · RainViewer"; color: "#cbd5e1"; font.pixelSize: page.em * 0.6 }
    }

    Rectangle {
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: page.em
        height: bar.implicitHeight + page.em
        radius: 0.6 * page.em
        color: Qt.rgba(0.04, 0.07, 0.13, 0.85)
        RowLayout {
            id: bar
            anchors.fill: parent
            anchors.margins: 0.5 * page.em
            Button { text: play.running ? qsTr("Pause") : qsTr("Play"); onClicked: play.running = !play.running }
            Slider { palette.midlight: "#475569"; palette.dark: "#38bdf8"; palette.window: "#e2e8f0"; palette.light: "white"; Layout.fillWidth: true; from: 0; to: Math.max(0, page.frames.length - 1); stepSize: 1; value: page.frame; onMoved: { play.running = false; page.frame = value } }
            Text { text: page.frames.length ? Qt.formatTime(new Date(page.frames[page.frame].time * 1000), "HH:mm") : page.note; color: "white"; Layout.preferredWidth: 4 * page.em }
            Button { text: "−"; onClicked: page.zoom = Math.max(3, page.zoom - 1) }
            Button { text: "+"; onClicked: page.zoom = Math.min(10, page.zoom + 1) }
        }
    }
    Timer { id: play; interval: 600; repeat: true; running: page.active && page.frames.length > 1; onTriggered: page.frame = (page.frame + 1) % page.frames.length }
}
