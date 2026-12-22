// The library (or an album, or favourites): a heading per month and the photos under it,
// as many to a row as fit. Select picks several to add to an album, take out or delete.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PhotoOrganizer

Item {
    id: page
    property real em: 16
    property bool wide: true
    signal open(int id)
    signal pickAlbum(var ids)
    signal goSettings()

    readonly property bool scoped: Library.scope >= 0
    readonly property real gap: 0.25 * em
    // Three across on a phone; on a wider screen, as many of about 10 em as fit.
    readonly property int columns: wide ? Math.max(3, Math.floor((grid.width + gap) / (10 * em + gap))) : 3
    onColumnsChanged: Library.columns = columns
    Component.onCompleted: Library.columns = columns
    property bool deleteArmed: false

    FolderDialog { id: importDialog; title: qsTr("Import from a card or folder"); onAccepted: Library.importFrom(selectedFolder) }
    FolderDialog { id: folderDialog; title: qsTr("Add a folder of photos"); onAccepted: Library.addFolder(selectedFolder) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.wide ? 1.5 * page.em : 0.75 * page.em
        anchors.bottomMargin: 0
        spacing: 0.6 * page.em

        RowLayout {
            Layout.fillWidth: true
            spacing: 0.5 * page.em
            ActionButton { visible: page.scoped; em: page.em; icon: "arrow-left"; onClicked: Library.scope = -1 }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text { text: Library.title; color: "#111827"; font.pixelSize: (page.wide ? 1.4 : 1.25) * page.em; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                Text {
                    color: "#6b7280"; font.pixelSize: 0.75 * page.em; elide: Text.ElideRight; Layout.fillWidth: true
                    text: Library.busy ? Library.busyNote
                        : Library.picking ? (Library.pickedCount ? qsTr("%1 picked").arg(Library.pickedCount) : qsTr("Tap photos to pick them"))
                        : page.scoped ? window.photos(Library.scopeCount) : Library.note
                }
            }
            ActionButton { visible: !Library.picking && Library.scopeCount > 0; em: page.em; icon: "square-check"; text: page.wide ? qsTr("Select") : ""; onClicked: { page.deleteArmed = false; Library.startPicking() } }
            ActionButton { visible: !Library.picking && !page.scoped; em: page.em; icon: "download"; primary: true; text: page.wide ? qsTr("Import") : ""; onClicked: importDialog.open() }
            ActionButton { visible: Library.picking; enabled: Library.pickedCount > 0; em: page.em; icon: "plus"; text: page.wide ? qsTr("Add to album") : ""; onClicked: page.pickAlbum(Library.picked()) }
            ActionButton {
                visible: Library.picking && page.scoped; enabled: Library.pickedCount > 0; em: page.em; icon: "x"; text: page.wide ? qsTr("Take out") : ""
                onClicked: { const n = Library.takeOut(Library.picked()); Library.stopPicking(); window.showToast(qsTr("Took out %1").arg(window.photos(n))) }
            }
            ActionButton {
                visible: Library.picking; enabled: Library.pickedCount > 0; em: page.em; danger: true; icon: "trash-2"
                text: page.deleteArmed ? qsTr("Press again") : page.wide ? qsTr("Delete") : ""
                onClicked: {
                    if (!page.deleteArmed) { page.deleteArmed = true; return }
                    const n = Library.trash(Library.picked()); page.deleteArmed = false; Library.stopPicking()
                    window.showToast(qsTr("Moved %1 to the trash").arg(window.photos(n)))
                }
            }
            ActionButton { visible: Library.picking; em: page.em; primary: true; text: qsTr("Done"); onClicked: { page.deleteArmed = false; Library.stopPicking() } }
        }

        ListView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: Library.rows
            cacheBuffer: 2 * height
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: page.wide ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }
            readonly property real cell: (width - (page.columns - 1) * page.gap) / page.columns
            delegate: Loader {
                required property bool header
                required property string title
                required property string note
                required property var ids
                width: grid.width
                sourceComponent: header ? heading : photoRow
                Component {
                    id: heading
                    RowLayout {
                        spacing: 0.5 * page.em
                        height: 2.8 * page.em
                        Text { text: title; color: "#111827"; font.bold: true; font.pixelSize: 1.05 * page.em; Layout.alignment: Qt.AlignBottom; Layout.bottomMargin: 0.4 * page.em }
                        Text { text: note; color: "#6b7280"; font.pixelSize: 0.75 * page.em; Layout.alignment: Qt.AlignBottom; Layout.bottomMargin: 0.45 * page.em }
                        Item { Layout.fillWidth: true }
                    }
                }
                Component {
                    id: photoRow
                    Row {
                        spacing: page.gap
                        bottomPadding: page.gap
                        Repeater {
                            model: ids
                            Rectangle {
                                id: cellItem
                                required property var modelData
                                readonly property int pid: modelData
                                readonly property bool picked: Library.picking && Library.pickedCount >= 0 && Library.isPicked(pid)
                                width: grid.cell
                                height: grid.cell
                                color: "#f3f4f6"
                                radius: page.wide ? 4 : 2
                                clip: true
                                Image {
                                    anchors.fill: parent
                                    anchors.margins: cellItem.picked ? 0.4 * page.em : 0
                                    source: Library.revision >= 0 ? Library.thumb(cellItem.pid) : ""
                                    sourceSize: Qt.size(320, 320)
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    Behavior on anchors.margins { NumberAnimation { duration: 100 } }
                                }
                                Icon {
                                    visible: Library.revision >= 0 && Library.isFavorite(cellItem.pid)
                                    anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 0.35 * page.em
                                    name: "heart"; color: "white"; filled: true; size: 0.9 * page.em
                                }
                                Rectangle { // the pick mark
                                    visible: Library.picking
                                    anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 0.35 * page.em
                                    width: 1.3 * page.em; height: width; radius: width / 2
                                    color: cellItem.picked ? "#2563eb" : Qt.rgba(0, 0, 0, 0.25)
                                    border.color: "white"; border.width: 2
                                    Icon { anchors.centerIn: parent; visible: cellItem.picked; name: "check"; color: "white"; size: 0.8 * page.em }
                                }
                                TapHandler {
                                    onTapped: Library.picking ? Library.togglePicked(cellItem.pid) : page.open(cellItem.pid)
                                    onLongPressed: { if (!Library.picking) Library.startPicking(); Library.togglePicked(cellItem.pid) }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Nothing to show.
    ColumnLayout {
        visible: Library.scopeCount === 0 && !Library.busy
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * page.em, 26 * page.em)
        spacing: page.em
        Text {
            Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; color: "#6b7280"
            text: page.scoped ? qsTr("Nothing here yet: add photos from the library (Select, then Add to album).")
                              : qsTr("No photos yet. Add a folder of photos, or try the sample photos.")
        }
        RowLayout {
            visible: !page.scoped
            Layout.alignment: Qt.AlignHCenter
            spacing: 0.5 * page.em
            ActionButton { em: page.em; primary: true; icon: "folder-plus"; text: qsTr("Add a folder"); onClicked: folderDialog.open() }
            ActionButton { em: page.em; icon: "sparkles"; text: qsTr("Sample photos"); onClicked: Library.addSamples() }
        }
    }
}
