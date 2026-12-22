// All boards as tiles, and a new board from a template.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property real em
    required property bool wide
    signal open(string id)

    readonly property var boards: Store.revision >= 0 ? Store.boards() : null

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 2 * page.em
        clip: true

        ColumnLayout {
            id: content
            x: page.em
            y: page.em
            width: parent.width - 2 * page.em
            spacing: page.em

            RowLayout {
                Text { text: qsTr("Boards"); font.pixelSize: page.em * 1.3; font.bold: true; color: Theme.text; Layout.fillWidth: true }
                Button { text: qsTr("+ New board"); onClicked: newBoard.open() }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: Math.max(1, Math.floor(width / (16 * page.em)))
                columnSpacing: page.em
                rowSpacing: page.em
                Repeater {
                    model: page.boards
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 6 * page.em
                        radius: 0.6 * page.em
                        color: Theme.surface
                        border.color: Theme.line
                        Rectangle { width: parent.width; height: 0.5 * page.em; radius: 0.3 * page.em; color: modelData.color }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: page.em
                            anchors.topMargin: 1.2 * page.em
                            Text { text: modelData.name; font.bold: true; font.pixelSize: page.em * 0.95; color: Theme.text; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: modelData.summary; color: Theme.muted; wrapMode: Text.Wrap; Layout.fillWidth: true; maximumLineCount: 2; elide: Text.ElideRight }
                            Item { Layout.fillHeight: true }
                        }
                        TapHandler { onTapped: page.open(modelData.id) }
                    }
                }
            }
            Text {
                visible: page.boards.length === 0
                text: qsTr("No boards yet. Make one with + New board.")
                color: Theme.muted
            }
        }
    }

    Dialog {
        id: newBoard
        title: qsTr("New board")
        anchors.centerIn: parent
        width: Math.min(24 * page.em, page.width - 2 * page.em)
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAboutToShow: { nameField.text = ""; nameField.forceActiveFocus() }
        onAccepted: page.open(Store.newBoard(nameField.text, templateBox.currentIndex))
        ColumnLayout {
            anchors.fill: parent
            TextField { id: nameField; placeholderText: qsTr("Name"); Layout.fillWidth: true; onAccepted: newBoard.accept() }
            Label { text: qsTr("Start from") }
            ComboBox {
                id: templateBox
                Layout.fillWidth: true
                model: [qsTr("Simple: To do, Doing, Done"), qsTr("Software: Backlog, In progress, Review, Done"),
                        qsTr("Content: Ideas, Writing, Editing, Published"), qsTr("Empty")]
            }
        }
    }
}
