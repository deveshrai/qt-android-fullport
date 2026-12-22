// An episode: its date and length, title and notes; play (it downloads first when it isn't
// here), download, and mark it heard or not.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: row
    property var episode: ({})
    implicitHeight: col.implicitHeight + 1.4 * Theme.em
    radius: 0.6 * Theme.em
    color: tap.pressed ? Theme.card : "transparent"
    RowLayout {
        anchors.fill: parent
        anchors.margins: 0.7 * Theme.em
        spacing: 0.8 * Theme.em
        ColumnLayout {
            id: col
            Layout.fillWidth: true
            spacing: 0.25 * Theme.em
            Text { text: row.episode.meta || ""; color: Theme.faint; font.pixelSize: 0.75 * Theme.em; font.weight: Font.DemiBold }
            Text {
                Layout.fillWidth: true
                text: (row.episode.playing ? "♪ " : "") + (row.episode.title || "")
                color: row.episode.playing ? Theme.accent : row.episode.played ? Theme.muted : Theme.ink
                font.pixelSize: 1.08 * Theme.em
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            Text { Layout.fillWidth: true; text: row.episode.summary || ""; color: Theme.muted; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
            Rectangle { // how far it was heard
                visible: (row.episode.heard || 0) > 0 && !row.episode.played
                Layout.preferredWidth: 8 * Theme.em
                Layout.preferredHeight: 0.25 * Theme.em
                radius: height / 2
                color: Theme.raised
                Rectangle { width: parent.width * (row.episode.heard || 0); height: parent.height; radius: parent.radius; color: Theme.accent }
            }
            Text { visible: row.episode.played === true; text: qsTr("Played"); color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
        }
        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            spacing: 0.2 * Theme.em
            Item { // download: progress while downloading, ✓ when here
                Layout.preferredWidth: 2.4 * Theme.em
                Layout.preferredHeight: 2.4 * Theme.em
                Icon { anchors.centerIn: parent; visible: row.episode.state === 0; name: "download"; size: 1.2 * Theme.em }
                Text { anchors.centerIn: parent; visible: row.episode.state === 1; text: Math.round((row.episode.progress || 0) * 100) + "%"; color: Theme.muted; font.pixelSize: 0.75 * Theme.em }
                Text { anchors.centerIn: parent; visible: row.episode.state === 2; text: "✓"; color: Theme.muted }
                TapHandler { enabled: row.episode.state === 0; onTapped: Music.downloadEpisode(row.episode.index) }
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: row.episode.played ? qsTr("Unmark") : qsTr("Mark")
                color: Theme.faint
                font.pixelSize: 0.75 * Theme.em
                TapHandler { onTapped: Music.markEpisode(row.episode.index) }
            }
        }
    }
    TapHandler { id: tap; onTapped: Music.playEpisode(row.episode.index) }
}
