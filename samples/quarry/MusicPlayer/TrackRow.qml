// A song in a list: its number (♪ when playing) or cover, its title and artist, its length.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: row
    property var item: ({})
    property bool showCover: false
    signal clicked()
    implicitHeight: (showCover ? 3.6 : 2.8) * Theme.em
    radius: 0.5 * Theme.em
    color: tap.pressed ? Theme.card : "transparent"
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 0.6 * Theme.em
        anchors.rightMargin: 0.8 * Theme.em
        spacing: 0.9 * Theme.em
        Text {
            visible: !row.showCover
            Layout.preferredWidth: 1.6 * Theme.em
            horizontalAlignment: Text.AlignHCenter
            text: row.item.playing ? "♪" : row.item.number || ""
            color: row.item.playing ? Theme.accent : Theme.faint
        }
        Cover {
            visible: row.showCover
            Layout.preferredWidth: 2.6 * Theme.em
            Layout.preferredHeight: 2.6 * Theme.em
            source: row.item.cover || ""
            tint: row.item.tint || "#6366f1"
            letters: row.item.letters || ""
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0.1 * Theme.em
            Text {
                Layout.fillWidth: true
                text: row.item.title || ""
                color: row.item.playing ? Theme.accent : Theme.ink
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                visible: row.showCover
                Layout.fillWidth: true
                text: (row.item.artist || "") + (row.item.album ? " · " + row.item.album : "")
                color: Theme.muted
                font.pixelSize: 0.85 * Theme.em
                elide: Text.ElideRight
            }
        }
        Text { text: row.item.length || ""; color: Theme.faint; font.pixelSize: 0.85 * Theme.em }
    }
    TapHandler { id: tap; onTapped: row.clicked() }
}
