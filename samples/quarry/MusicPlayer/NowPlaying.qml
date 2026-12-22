// Now Playing: the cover big, the title, the bar, the controls, and what's next. Over the
// whole window; side by side when there's room.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: np
    property bool compact: false
    signal closed()
    readonly property var n: Music.now
    readonly property bool episode: n.episode === true
    gradient: Gradient {
        GradientStop { position: 0; color: Qt.darker(np.n.tint || "#333", 1.6) }
        GradientStop { position: 0.75; color: Theme.bg }
    }
    // Swallow touches so the pages under it don't get them.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: w => w.accepted = true }

    RowLayout {
        id: top
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: Theme.em
        RoundButton2 { icon: "chevron-down"; onClicked: np.closed() }
        Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: qsTr("NOW PLAYING"); color: Theme.muted; font.pixelSize: 0.8 * Theme.em; font.weight: Font.DemiBold }
        RowLayout {
            spacing: 0
            Text { text: Music.sleepNote; color: Theme.muted; font.pixelSize: 0.8 * Theme.em; visible: text !== "" }
            RoundButton2 { icon: "moon"; on: Music.sleepNote !== ""; onClicked: Music.sleep() }
        }
    }

    GridLayout {
        anchors.top: top.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: (np.compact ? 1.2 : 2.4) * Theme.em
        columns: np.compact ? 1 : 2
        columnSpacing: 3 * Theme.em
        rowSpacing: Theme.em

        // The cover, and the controls under it.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: np.compact ? -1 : 1
            Layout.alignment: Qt.AlignTop
            spacing: 0.8 * Theme.em
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 8 * Theme.em
                Cover {
                    readonly property real side: Math.min(parent.width, parent.height)
                    width: side
                    height: side
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: np.n.cover || ""
                    tint: np.n.tint || Theme.raised
                    letters: np.n.letters || "♪"
                }
            }
            Text { Layout.fillWidth: true; text: np.n.title || ""; color: Theme.ink; font.pixelSize: 1.7 * Theme.em; font.weight: Font.Bold; elide: Text.ElideRight }
            Text { Layout.fillWidth: true; text: np.n.subtitle || ""; color: Theme.muted; font.pixelSize: 1.05 * Theme.em; elide: Text.ElideRight }
            SeekBar {
                Layout.fillWidth: true
                value: Music.duration > 0 ? Music.position / Music.duration : 0
                onMoved: v => Music.seek(v)
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: Music.clock(Music.position); color: Theme.faint; font.pixelSize: 0.85 * Theme.em }
                Item { Layout.fillWidth: true }
                Text { text: Music.clock(Music.duration); color: Theme.faint; font.pixelSize: 0.85 * Theme.em }
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 1.2 * Theme.em
                RoundButton2 { icon: "shuffle"; on: Music.shuffle; opacity: np.episode ? 0 : 1; enabled: !np.episode; onClicked: Music.toggleShuffle() }
                RoundButton2 { icon: np.episode ? "rotate-ccw" : "skip-back"; size: 3 * Theme.em; onClicked: Music.previous() }
                RoundButton2 { icon: Music.playing ? "pause-dark" : "play-dark"; filled: true; size: 4.4 * Theme.em; onClicked: Music.togglePlay() }
                RoundButton2 { icon: np.episode ? "rotate-cw" : "skip-forward"; size: 3 * Theme.em; onClicked: Music.next() }
                RoundButton2 { icon: Music.repeat === 2 ? "repeat-1" : "repeat"; on: Music.repeat > 0; opacity: np.episode ? 0 : 1; enabled: !np.episode; onClicked: Music.cycleRepeat() }
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 18 * Theme.em)
                spacing: 0.5 * Theme.em
                Icon { name: "volume-2"; size: 1.1 * Theme.em; opacity: 0.75 }
                SeekBar { Layout.fillWidth: true; value: Music.volume; onMoved: v => Music.volume = v }
            }
        }

        // Up next (not on a phone: there it would squeeze the cover).
        ColumnLayout {
            visible: !np.compact
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            spacing: 0.5 * Theme.em
            Text { text: qsTr("UP NEXT"); color: Theme.muted; font.pixelSize: 0.8 * Theme.em; font.weight: Font.DemiBold }
            ListView {
                id: next
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: Music.upNext
                boundsBehavior: Flickable.StopAtBounds
                delegate: TrackRow {
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    item: ({ title: modelData.title, artist: modelData.subtitle, cover: modelData.cover, tint: modelData.tint, letters: modelData.letters, length: modelData.length })
                    showCover: true
                    onClicked: Music.playQueueAt(index)
                }
                Text { visible: next.count === 0; text: qsTr("Nothing after this one."); color: Theme.faint }
            }
        }
    }
}
