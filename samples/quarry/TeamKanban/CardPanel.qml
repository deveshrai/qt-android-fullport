// A card's details, at the side (the whole screen on a phone): title, notes, labels, who's
// on it, the due date, a checklist, and moving it. Saved when the panel closes.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: panel
    required property real em
    edge: Qt.RightEdge
    modal: true
    interactive: opened

    property string boardId: ""
    property string cardId: ""
    property var board: ({})
    property var card: ({})
    property var checks: []
    property var labelIds: []

    function openCard(board, id) {
        boardId = board
        cardId = id
        reload()
        open()
    }
    function reload() {
        board = Store.board(boardId)
        for (const column of board.columns)
            for (const c of column.cards)
                if (c.id === cardId) {
                    card = c
                    checks = c.checks.map(x => ({ id: x.id, text: x.text, done: x.done }))
                    labelIds = c.labelIds.slice()
                    titleField.text = c.title
                    notesArea.text = c.notes
                    dueField.text = c.due
                    personBox.currentIndex = Math.max(0, board.members.findIndex(m => m.id === c.personId) + 1)
                    return
                }
    }
    function save() {
        if (!cardId) return
        Store.updateCard(boardId, cardId, {
            title: titleField.text.trim() || card.title,
            notes: notesArea.text,
            due: dueField.text.trim(),
            person: personBox.currentIndex > 0 ? board.members[personBox.currentIndex - 1].id : "",
            labels: labelIds,
            checks: checks
        })
    }
    function setDue(days) {
        const d = new Date()
        d.setDate(d.getDate() + days)
        dueField.text = Qt.formatDate(d, "yyyy-MM-dd")
    }
    onClosed: save()

    background: Rectangle { color: Theme.surface }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 0.6 * panel.em

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: panel.em
                Text { text: (panel.board.name || "") ; color: Theme.muted; Layout.fillWidth: true; elide: Text.ElideRight }
                Button { text: qsTr("Done"); onClicked: panel.close() }
            }
            TextField {
                id: titleField
                Layout.fillWidth: true
                Layout.leftMargin: panel.em
                Layout.rightMargin: panel.em
                font.pixelSize: panel.em * 1.1
                font.bold: true
            }
            TextArea {
                id: notesArea
                Layout.fillWidth: true
                Layout.leftMargin: panel.em
                Layout.rightMargin: panel.em
                Layout.preferredHeight: 6 * panel.em
                placeholderText: qsTr("Notes")
                wrapMode: TextArea.Wrap
            }

            Label { text: qsTr("Labels"); font.bold: true; Layout.leftMargin: panel.em }
            Flow {
                Layout.fillWidth: true
                Layout.leftMargin: panel.em
                Layout.rightMargin: panel.em
                spacing: 0.4 * panel.em
                Repeater {
                    model: panel.board.labels || []
                    Chip {
                        required property var modelData
                        text: modelData.name
                        tint: modelData.color
                        checkable: true
                        checked: panel.labelIds.indexOf(modelData.id) >= 0
                        onClicked: {
                            const ids = panel.labelIds.slice()
                            const i = ids.indexOf(modelData.id)
                            if (i >= 0) ids.splice(i, 1); else ids.push(modelData.id)
                            panel.labelIds = ids
                        }
                    }
                }
            }

            GridLayout {
                columns: 2
                Layout.fillWidth: true
                Layout.leftMargin: panel.em
                Layout.rightMargin: panel.em
                Label { text: qsTr("Who") }
                ComboBox {
                    id: personBox
                    Layout.fillWidth: true
                    model: [qsTr("Nobody")].concat((panel.board.members || []).map(m => m.name))
                }
                Label { text: qsTr("Due") }
                RowLayout {
                    TextField { id: dueField; placeholderText: "YYYY-MM-DD"; Layout.fillWidth: true; inputMethodHints: Qt.ImhDate }
                    ToolButton { text: qsTr("Today"); onClicked: panel.setDue(0) }
                    ToolButton { text: qsTr("+1 week"); onClicked: panel.setDue(7) }
                    ToolButton { text: "×"; onClicked: dueField.text = "" }
                }
            }

            Label {
                text: qsTr("Checklist") + (panel.checks.length ? "  " + panel.checks.filter(c => c.done).length + "/" + panel.checks.length : "")
                font.bold: true
                Layout.leftMargin: panel.em
            }
            Repeater {
                model: panel.checks
                RowLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.leftMargin: panel.em
                    Layout.rightMargin: panel.em
                    CheckBox {
                        checked: modelData.done
                        text: modelData.text
                        Layout.fillWidth: true
                        onToggled: {
                            const list = panel.checks.slice()
                            list[index] = { id: modelData.id, text: modelData.text, done: checked }
                            panel.checks = list
                        }
                    }
                    ToolButton {
                        text: "×"
                        onClicked: { const list = panel.checks.slice(); list.splice(index, 1); panel.checks = list }
                    }
                }
            }
            TextField {
                Layout.fillWidth: true
                Layout.leftMargin: panel.em
                Layout.rightMargin: panel.em
                placeholderText: qsTr("+ Add an item")
                onAccepted: {
                    if (!text.trim()) return
                    panel.checks = panel.checks.concat([{ id: Date.now().toString(16) + Math.random().toString(16).slice(2, 6), text: text.trim(), done: false }])
                    text = ""
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: panel.em
                Button { text: qsTr("← Move"); onClicked: { panel.save(); Store.moveCardToNextColumn(panel.boardId, panel.cardId, -1); panel.reload() } }
                Button { text: qsTr("Move →"); onClicked: { panel.save(); Store.moveCardToNextColumn(panel.boardId, panel.cardId, 1); panel.reload() } }
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Delete")
                    onClicked: { Store.deleteCard(panel.boardId, panel.cardId); panel.cardId = ""; panel.close() }
                }
            }
        }
    }
}
