// Where the music is, the samples, and the downloaded episodes.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Dialogs

Flickable {
    id: page
    property bool compact: false
    contentHeight: col.implicitHeight + 2 * Theme.em
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    ColumnLayout {
        id: col
        x: page.compact ? Theme.em : 2 * Theme.em
        y: Theme.em
        width: Math.min(parent.width - 2 * x, 40 * Theme.em)
        spacing: Theme.em
        PageHeader { Layout.fillWidth: true; title: qsTr("Settings") }
        Section {
            title: qsTr("Music")
            Text { Layout.fillWidth: true; text: Music.musicDir; color: Theme.ink; elide: Text.ElideLeft }
            Text { Layout.fillWidth: true; text: Music.libraryNote; color: Theme.muted }
            Flow {
                Layout.fillWidth: true
                Layout.preferredWidth: 0
                spacing: 0.5 * Theme.em
                PillButton { text: qsTr("Choose a folder"); icon: "folder-open"; onClicked: folders.open() }
                PillButton { text: qsTr("Look again"); icon: "refresh-cw"; onClicked: Music.rescan() }
                PillButton { text: qsTr("Use the samples"); icon: "sparkles"; onClicked: Music.useSamples() }
            }
        }
        Section {
            title: qsTr("Podcasts")
            Text { Layout.fillWidth: true; text: Music.downloadsNote; color: Theme.muted }
            PillButton {
                text: Music.deleteArmed ? qsTr("Press again to delete them") : qsTr("Delete downloads")
                icon: "trash-2"
                filled: Music.deleteArmed
                onClicked: Music.deleteDownloads()
            }
        }
        Section {
            title: qsTr("About")
            Text {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: Theme.muted
                text: qsTr("A music and podcast player made with Qt Quick and Qt Multimedia: a port of PeroxIDE's music-player sample. The sample albums and podcast are made by the app itself.\n\nFree to use in your own apps: MIT or Apache-2.0 license (LICENSE.txt). Icons: Lucide, ISC and MIT licenses. Made with Qt, under the LGPL version 3.")
            }
        }
    }
    FolderDialog {
        id: folders
        title: qsTr("Where's your music?")
        onAccepted: Music.chooseMusic(selectedFolder)
    }
    component Section: Rectangle {
        default property alias content: inner.data
        property string title
        Layout.fillWidth: true
        implicitHeight: inner.implicitHeight + 2 * Theme.em
        radius: 0.8 * Theme.em
        color: Theme.panel
        border.color: Theme.line
        ColumnLayout {
            id: inner
            x: Theme.em
            y: Theme.em
            width: parent.width - 2 * Theme.em
            spacing: 0.6 * Theme.em
            Text { text: parent.parent.title; color: Theme.ink; font.pixelSize: 1.1 * Theme.em; font.weight: Font.DemiBold }
        }
    }
}
