// Settings: the folders the library shows, looking again, importing; the thumbnails.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PhotoOrganizer

Flickable {
    id: page
    property real em: 16
    property bool wide: true

    contentHeight: col.implicitHeight + 2 * em
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    onVisibleChanged: if (visible) Library.thumbsNoteChanged()

    FolderDialog { id: folderDialog; title: qsTr("Add a folder of photos"); onAccepted: Library.addFolder(selectedFolder) }
    FolderDialog { id: importDialog; title: qsTr("Import from a card or folder"); onAccepted: Library.importFrom(selectedFolder) }

    component Card: Rectangle {
        default property alias content: inner.data
        Layout.fillWidth: true
        implicitHeight: inner.implicitHeight + 2 * page.em
        radius: 0.7 * page.em
        border.color: "#e5e7eb"
        ColumnLayout { id: inner; x: page.em; y: page.em; width: parent.width - 2 * page.em; spacing: 0.6 * page.em }
    }

    ColumnLayout {
        id: col
        x: page.wide ? 1.5 * page.em : 0.75 * page.em
        y: x
        width: Math.min(page.width - 2 * x, 40 * page.em)
        spacing: page.em

        ColumnLayout {
            spacing: 0
            Text { text: qsTr("Settings"); color: "#111827"; font.pixelSize: (page.wide ? 1.4 : 1.25) * page.em; font.bold: true }
            Text { text: Library.busy ? Library.busyNote : Library.note; color: "#6b7280"; font.pixelSize: 0.75 * page.em }
        }

        Card {
            Text { text: qsTr("Your photo folders"); color: "#111827"; font.bold: true }
            Text {
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: "#6b7280"; font.pixelSize: 0.75 * page.em
                text: qsTr("The library shows every photo in these folders and the folders inside them: JPEG, PNG, WebP, GIF, TIFF, BMP. Nothing is moved or changed; albums and favourites are kept by the app.")
            }
            Repeater {
                model: Library.folders
                RowLayout {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    Icon { name: "folder-open"; color: "#6b7280"; size: page.em }
                    Text { text: modelData; color: "#111827"; elide: Text.ElideMiddle; Layout.fillWidth: true }
                    ActionButton { em: page.em; icon: "x"; onClicked: Library.removeFolder(index) }
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 0.5 * page.em
                ActionButton { em: page.em; primary: true; icon: "folder-plus"; text: qsTr("Add a folder"); onClicked: folderDialog.open() }
                ActionButton { em: page.em; enabled: !Library.busy; icon: "refresh-cw"; text: qsTr("Look again"); onClicked: Library.rescan() }
                ActionButton { em: page.em; enabled: !Library.busy && Library.folders.length > 0; icon: "download"; text: qsTr("Import from a card or folder"); onClicked: importDialog.open() }
            }
        }

        Card {
            Text { text: qsTr("Thumbnails"); color: "#111827"; font.bold: true }
            Text { text: Library.thumbsNote; color: "#6b7280"; font.pixelSize: 0.75 * page.em; wrapMode: Text.Wrap; Layout.fillWidth: true }
            Flow {
                Layout.fillWidth: true
                spacing: 0.5 * page.em
                ActionButton { em: page.em; icon: "trash-2"; text: qsTr("Clear them"); onClicked: Library.clearThumbs() }
                ActionButton { em: page.em; enabled: !Library.busy; icon: "sparkles"; text: qsTr("Add sample photos"); onClicked: Library.addSamples() }
            }
        }
    }
}
