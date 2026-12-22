// A column: its name and card count (red past its limit), its cards, and a field to add one.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: col
    required property real em
    required property string boardId
    required property var column
    required property var cards
    property bool first: false
    property bool last: false
    property int dropIndicator: -1
    readonly property string columnId: column.id
    signal openCard(string id)
    signal startDrag(var card, point pos)
    signal moveDrag(point pos)
    signal endDrag()

    radius: 0.6 * em
    color: Theme.column

    // Where a card dropped at y (in this column) lands, counted in the column's whole list
    // without the dragged card (search and filters may hide some).
    function indexAt(y) {
        const p = mapToItem(list.contentItem, 0, y)
        let i = 0
        for (; i < list.count; ++i) {
            const d = list.itemAtIndex(i)
            if (d && p.y < d.y + d.height / 2) break
        }
        if (i >= cards.length) return column.cards.length
        const id = cards[i].id
        return column.cards.filter(c => c.id !== excludeId).findIndex(c => c.id === id)
    }
    property string excludeId: ""   // the card being dragged (from any column)
    property string draggingId: ""  // a card of this column being dragged

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0.6 * col.em
        spacing: 0.5 * col.em

        RowLayout {
            Layout.fillWidth: true
            Text { text: col.column.name; font.bold: true; color: Theme.text; elide: Text.ElideRight; Layout.fillWidth: true }
            Text {
                readonly property bool over: col.column.wip > 0 && col.column.cards.length > col.column.wip
                text: col.column.cards.length + (col.column.wip > 0 ? " / " + col.column.wip : "")
                color: over ? Theme.late : Theme.muted
                font.bold: over
            }
            ToolButton { text: "⋯"; onClicked: menu.popup() }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 0.5 * col.em
            model: col.cards
            interactive: col.draggingId === ""
            delegate: CardItem {
                required property var modelData
                em: col.em
                card: modelData
                width: list.width
                onClicked: col.openCard(modelData.id)
                onDragStarted: pos => { col.draggingId = modelData.id; col.startDrag(modelData, mapToItem(col, pos.x, pos.y)) }
                onDragMoved: pos => col.moveDrag(mapToItem(col, pos.x, pos.y))
                onDragEnded: { col.endDrag(); col.draggingId = "" }
            }
            // Where a dragged card would land.
            Rectangle {
                visible: col.dropIndicator >= 0
                parent: list.contentItem
                width: list.width
                height: 3
                radius: 1.5
                color: Theme.accent
                y: {
                    if (col.dropIndicator < 0 || list.count === 0) return 0
                    const visibleIndex = Math.min(col.dropIndicator, list.count)
                    const d = list.itemAtIndex(Math.min(visibleIndex, list.count - 1))
                    if (!d) return 0
                    return visibleIndex >= list.count ? d.y + d.height + list.spacing / 2 - 1 : d.y - list.spacing / 2 - 1
                }
            }
            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: qsTr("No cards")
                color: Theme.muted
            }
        }

        TextField {
            id: addField
            Layout.fillWidth: true
            placeholderText: qsTr("+ Add a card")
            onAccepted: {
                if (Store.addCard(col.boardId, col.column.id, text) !== "") text = ""
            }
        }
    }

    Menu {
        id: menu
        MenuItem { text: qsTr("Rename…"); onTriggered: { renameField.text = col.column.name; wipBox.value = col.column.wip; editDialog.open() } }
        MenuItem { text: qsTr("Move left"); enabled: !col.first; onTriggered: Store.moveColumn(col.boardId, col.column.id, -1) }
        MenuItem { text: qsTr("Move right"); enabled: !col.last; onTriggered: Store.moveColumn(col.boardId, col.column.id, 1) }
        MenuItem { text: qsTr("Delete column"); onTriggered: Store.deleteColumn(col.boardId, col.column.id) }
    }

    Dialog {
        id: editDialog
        title: qsTr("Column")
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: Store.updateColumn(col.boardId, col.column.id, renameField.text, wipBox.value)
        ColumnLayout {
            TextField { id: renameField; Layout.fillWidth: true; Layout.preferredWidth: 16 * col.em }
            Label { text: qsTr("At most this many cards at once (0: no limit)") }
            SpinBox { id: wipBox; from: 0; to: 99 }
        }
    }
}
