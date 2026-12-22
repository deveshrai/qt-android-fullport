// What's playing, under every page: tap it for Now Playing. Wide, it has every control;
// on a phone, play and next, with the progress as a line along its top.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: mini
    property bool compact: false
    // Room for the time bar and the volume as well as the buttons.
    readonly property bool roomy: !compact && width >= 58 * Theme.em
    signal opened()
    readonly property var n: Music.now
    readonly property bool episode: n.episode === true
    implicitHeight: (compact ? 4 : 5.4) * Theme.em
    color: Theme.panel
    Rectangle { width: parent.width; height: 1; color: Theme.line }
    Rectangle { // the progress as a line, when there's no room for the bar
        visible: !mini.roomy
        y: 1
        width: parent.width * (Music.duration > 0 ? Music.position / Music.duration : 0)
        height: 0.15 * Theme.em
        color: Theme.accent
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.em
        anchors.rightMargin: Theme.em
        spacing: Theme.em
        // What it is: opens Now Playing.
        RowLayout {
            Layout.fillWidth: mini.compact
            Layout.preferredWidth: mini.compact ? -1 : 16 * Theme.em
            spacing: 0.8 * Theme.em
            Cover {
                Layout.preferredWidth: (mini.compact ? 2.8 : 3.6) * Theme.em
                Layout.preferredHeight: Layout.preferredWidth
                source: mini.n.cover || ""
                tint: mini.n.tint || Theme.raised
                letters: mini.n.letters || "♪"
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0.1 * Theme.em
                Text { Layout.fillWidth: true; text: mini.n.title || qsTr("Nothing playing"); color: Theme.ink; font.weight: Font.DemiBold; elide: Text.ElideRight }
                Text { Layout.fillWidth: true; text: mini.n.subtitle || qsTr("Choose an album, a song or an episode"); color: Theme.muted; font.pixelSize: 0.85 * Theme.em; elide: Text.ElideRight }
            }
            TapHandler { onTapped: if (mini.n.title) mini.opened() }
        }
        Item { visible: !mini.compact; Layout.fillWidth: true }
        RoundButton2 { visible: !mini.compact; icon: mini.episode ? "" : "shuffle"; on: Music.shuffle; opacity: mini.episode ? 0 : 1; onClicked: Music.toggleShuffle() }
        RoundButton2 { visible: !mini.compact; icon: mini.episode ? "rotate-ccw" : "skip-back"; onClicked: Music.previous() }
        RoundButton2 { icon: Music.playing ? "pause-dark" : "play-dark"; filled: true; size: (mini.compact ? 2.6 : 3) * Theme.em; onClicked: Music.togglePlay() }
        RoundButton2 { icon: mini.episode ? "rotate-cw" : "skip-forward"; onClicked: Music.next() }
        RoundButton2 { visible: !mini.compact; icon: Music.repeat === 2 ? "repeat-1" : "repeat"; on: Music.repeat > 0; opacity: mini.episode ? 0 : 1; onClicked: Music.cycleRepeat() }
        RowLayout {
            visible: mini.roomy
            Layout.preferredWidth: 14 * Theme.em
            spacing: 0.5 * Theme.em
            Text { text: Music.clock(Music.position); color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
            SeekBar { Layout.fillWidth: true; value: Music.duration > 0 ? Music.position / Music.duration : 0; onMoved: v => Music.seek(v) }
            Text { text: Music.clock(Music.duration); color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
        }
        Item { visible: !mini.compact; Layout.fillWidth: true }
        RowLayout {
            visible: mini.roomy
            spacing: 0.3 * Theme.em
            Icon { name: "volume-2"; size: 1.1 * Theme.em; opacity: 0.75 }
            SeekBar { Layout.preferredWidth: 7 * Theme.em; value: Music.volume; onMoved: v => Music.volume = v }
        }
        RoundButton2 { visible: mini.roomy; icon: "list-music"; onClicked: mini.opened() }
    }
}
