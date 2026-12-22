// Albums: favourites first, then yours, each with its newest photo as a cover.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PhotoOrganizer

Flickable {
    id: page
    property real em: 16
    property bool wide: true
    signal openAlbum(int index)

    contentHeight: col.implicitHeight + 2 * em
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    ColumnLayout {
        id: col
        x: page.wide ? 1.5 * page.em : 0.75 * page.em
        y: x
        width: page.width - 2 * x
        spacing: page.em
        ColumnLayout {
            spacing: 0
            Text { text: qsTr("Albums"); color: "#111827"; font.pixelSize: (page.wide ? 1.4 : 1.25) * page.em; font.bold: true }
            Text { text: (Library.albums.length === 2 ? qsTr("1 album") : qsTr("%1 albums").arg(Library.albums.length - 1)) + qsTr(", and your favourites"); color: "#6b7280"; font.pixelSize: 0.75 * page.em }
        }
        // Tiles of about 11 em on a wide screen; two across on a phone.
        Flow {
            id: tiles
            Layout.fillWidth: true
            spacing: page.em
            readonly property real tile: page.wide ? 11 * page.em : (width - spacing) / 2
            Repeater {
                model: Library.albums
                ColumnLayout {
                    required property var modelData
                    width: tiles.tile
                    spacing: 0.25 * page.em
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: width
                        radius: 0.6 * page.em
                        color: "#f3f4f6"
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: modelData.cover
                            sourceSize: Qt.size(320, 320)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Icon {
                            visible: !modelData.cover
                            anchors.centerIn: parent
                            name: modelData.index === 0 ? "heart" : "book-image"
                            color: "#9ca3af"
                            size: 2 * page.em
                        }
                        TapHandler { onTapped: page.openAlbum(modelData.index) }
                    }
                    Text { text: modelData.name; color: "#111827"; font.weight: Font.DemiBold; elide: Text.ElideRight; Layout.fillWidth: true }
                    Text { text: modelData.note; color: "#6b7280"; font.pixelSize: 0.75 * page.em }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: "#6b7280"
            font.pixelSize: 0.75 * page.em
            text: qsTr("To make an album, pick photos in the library (Select) and add them, or add one from the viewer.")
        }
    }
}
