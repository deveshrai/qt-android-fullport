// Add to an album: one of yours, or a new one.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PhotoOrganizer

Dialog {
    id: picker
    property real em: 16
    property var ids: []
    signal added(string text)

    function add(name) {
        const n = Library.addToAlbum(name, ids)
        added(n === 0 ? qsTr("Already in %1").arg(name) : qsTr("Added %1 to %2").arg(window.photos(n)).arg(name))
        Library.stopPicking()
        close()
    }

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 2 * em : 22 * em, 24 * em)
    title: qsTr("Add to an album")
    onOpened: newName.text = ""

    ColumnLayout {
        anchors.fill: parent
        spacing: 0.5 * picker.em
        Repeater {
            model: Library.albums.slice(1) // not Favourites: that's the heart
            ItemDelegate {
                required property var modelData
                Layout.fillWidth: true
                text: modelData.name + "  ·  " + modelData.note
                onClicked: picker.add(modelData.name)
            }
        }
        Text { text: qsTr("Or a new album"); color: "#6b7280"; font.pixelSize: 0.75 * picker.em; Layout.topMargin: 0.4 * picker.em }
        RowLayout {
            Layout.fillWidth: true
            TextField { id: newName; placeholderText: qsTr("Name"); Layout.fillWidth: true; onAccepted: if (text.trim()) picker.add(text.trim()) }
            ActionButton { em: picker.em; primary: true; enabled: newName.text.trim().length > 0; text: qsTr("Make it"); onClicked: picker.add(newName.text.trim()) }
        }
    }
}
