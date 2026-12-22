// Albums as a grid of covers; one album, opened over it, with its songs.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: page
    property bool compact: false

    // The grid.
    GridView {
        id: grid
        visible: Music.openAlbum < 0
        anchors.fill: parent
        anchors.leftMargin: page.compact ? 0.6 * Theme.em : 1.6 * Theme.em
        anchors.rightMargin: anchors.leftMargin
        readonly property int columns: Math.max(page.compact ? 2 : 3, Math.floor(width / (page.compact ? 9.5 * Theme.em : 11 * Theme.em)))
        cellWidth: width / columns
        cellHeight: cellWidth + 3.4 * Theme.em
        model: Music.albums
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        header: Item {
            width: grid.width
            height: 4.6 * Theme.em
            PageHeader {
                anchors.fill: parent
                anchors.margins: 0.4 * Theme.em
                title: qsTr("Albums")
                Text { visible: Music.scanning; text: Music.libraryNote; color: Theme.muted; font.pixelSize: 0.85 * Theme.em }
            }
        }
        delegate: Item {
            required property var modelData
            width: grid.cellWidth
            height: grid.cellHeight
            Column {
                anchors.fill: parent
                anchors.margins: 0.4 * Theme.em
                spacing: 0.4 * Theme.em
                Cover {
                    width: parent.width
                    height: width
                    source: modelData.cover
                    tint: modelData.tint
                    letters: modelData.letters
                    scale: tap.pressed ? 0.97 : 1
                    Behavior on scale { NumberAnimation { duration: 90 } }
                }
                Text { width: parent.width; text: modelData.title; color: Theme.ink; font.weight: Font.DemiBold; elide: Text.ElideRight }
                Text { width: parent.width; text: modelData.artist; color: Theme.muted; font.pixelSize: 0.85 * Theme.em; elide: Text.ElideRight }
            }
            TapHandler { id: tap; onTapped: Music.openAlbum = modelData.index }
        }
        ScrollBar.vertical: ScrollBar {}
        Text {
            visible: grid.count === 0 && !Music.scanning
            anchors.centerIn: parent
            width: Math.min(parent.width, 24 * Theme.em)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("No music here yet. Choose your music folder in Settings, or load the samples.")
            color: Theme.muted
        }
    }

    // One album.
    Flickable {
        visible: Music.openAlbum >= 0
        anchors.fill: parent
        contentHeight: albumCol.implicitHeight + 2 * Theme.em
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: albumCol
            readonly property var a: Music.album
            x: page.compact ? Theme.em : 2 * Theme.em
            y: Theme.em
            width: parent.width - 2 * x
            spacing: Theme.em
            PillButton { text: qsTr("Albums"); icon: "arrow-left"; onClicked: Music.openAlbum = -1 }
            GridLayout {
                Layout.fillWidth: true
                columns: page.compact ? 1 : 2
                columnSpacing: 1.8 * Theme.em
                rowSpacing: Theme.em
                Cover {
                    Layout.preferredWidth: page.compact ? Math.min(albumCol.width, 16 * Theme.em) : 15 * Theme.em
                    Layout.preferredHeight: Layout.preferredWidth
                    Layout.alignment: page.compact ? Qt.AlignHCenter : Qt.AlignTop
                    source: albumCol.a.cover || ""
                    tint: albumCol.a.tint || "#6366f1"
                    letters: albumCol.a.letters || ""
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignBottom
                    spacing: 0.3 * Theme.em
                    Text { text: qsTr("ALBUM"); color: Theme.muted; font.pixelSize: 0.75 * Theme.em; font.weight: Font.DemiBold }
                    Text { Layout.fillWidth: true; text: albumCol.a.title || ""; color: Theme.ink; font.pixelSize: (page.compact ? 1.9 : 2.6) * Theme.em; font.weight: Font.Bold; wrapMode: Text.Wrap }
                    Text { Layout.fillWidth: true; text: albumCol.a.artist || ""; color: Theme.ink; font.pixelSize: 1.15 * Theme.em; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Text { text: albumCol.a.meta || ""; color: Theme.muted }
                    RowLayout {
                        Layout.topMargin: 0.5 * Theme.em
                        spacing: 0.6 * Theme.em
                        PillButton { text: qsTr("Play"); icon: "play"; filled: true; onClicked: Music.playAlbum(false) }
                        PillButton { text: qsTr("Shuffle"); icon: "shuffle"; onClicked: Music.playAlbum(true) }
                    }
                }
            }
            Repeater {
                model: albumCol.a.tracks || []
                TrackRow {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    item: modelData
                    onClicked: Music.playAlbumTrack(index)
                }
            }
        }
    }
}
