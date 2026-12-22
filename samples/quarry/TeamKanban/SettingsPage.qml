// Your name (it decides "Mine" and My work), the folder the boards live in (a synced one
// shares them), and exporting a board as Markdown.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Item {
    id: page
    required property real em
    required property string boardId
    signal toast(string text)

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: content
            x: page.em
            y: page.em
            width: Math.min(parent.width - 2 * page.em, 36 * page.em)
            spacing: 0.7 * page.em
            Text { text: qsTr("Settings"); font.pixelSize: page.em * 1.3; font.bold: true; color: Theme.text }

            Label { text: qsTr("Your name, as on the boards"); font.bold: true }
            TextField {
                Layout.fillWidth: true
                text: Store.me
                onEditingFinished: Store.me = text
            }

            Label { text: qsTr("Boards folder"); font.bold: true; Layout.topMargin: 0.5 * page.em }
            Text { text: Store.folder; color: Theme.muted; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
            Text {
                text: qsTr("Choose a folder Dropbox, iCloud Drive, OneDrive or Syncthing shares, and everyone with it works on the same boards. Changes merge card by card.")
                color: Theme.muted
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Button { text: qsTr("Choose a folder…"); onClicked: folderDialog.open() }

            Label { text: qsTr("Export"); font.bold: true; Layout.topMargin: 0.5 * page.em }
            Button {
                text: qsTr("Export the open board as Markdown")
                enabled: page.boardId !== ""
                onClicked: {
                    const file = Store.exportMarkdown(page.boardId)
                    page.toast(file ? qsTr("Saved %1").arg(file) : qsTr("Couldn't export the board."))
                }
            }
            Text {
                Layout.topMargin: page.em
                text: qsTr("A Qt Quick port of the PeroxIDE sample Team Kanban.")
                color: Theme.muted
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }

    FolderDialog {
        id: folderDialog
        onAccepted: { Store.chooseFolder(selectedFolder); page.toast(qsTr("Boards are now in %1").arg(Store.folder)) }
    }
}
