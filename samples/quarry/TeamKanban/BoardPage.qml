// One board: its columns side by side (one at a time, with tabs, on a phone), search and
// filters, and dragging cards between columns.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    required property real em
    required property bool wide
    required property string boardId
    signal back()
    signal openCard(string id)
    signal toast(string text)

    readonly property var board: Store.revision >= 0 ? boardId ? Store.board(boardId) : ({}) : null
    readonly property var columns: board.columns || []
    property int phoneColumn: 0
    property string search: ""
    property bool onlyMine: false
    property bool onlySoon: false
    readonly property string myId: Store.revision >= 0 ? boardId ? Store.memberIdForMe(boardId) : "" : ""

    function visibleCards(cards) {
        const q = search.toLowerCase()
        return cards.filter(c => {
            if (onlyMine && c.personId !== myId) return false
            if (onlySoon && c.dueState === "") return false
            if (!q) return true
            return c.title.toLowerCase().includes(q) || c.notes.toLowerCase().includes(q)
                || c.labels.some(l => l.name.toLowerCase().includes(q))
        })
    }

    // Dragging: the card being carried, and where it would land.
    property var dragCard: null
    property string dropColumn: ""
    property int dropIndex: -1
    property point lastPos
    function dragTo(pos) {
        lastPos = pos
        dropColumn = ""
        for (let i = 0; i < columnsRepeater.count; ++i) {
            const col = columnsRepeater.itemAt(i)
            if (!col || !col.visible) continue
            const p = col.mapFromItem(page, pos.x, pos.y)
            if (p.x >= 0 && p.x <= col.width && p.y >= 0 && p.y <= col.height) {
                dropColumn = col.columnId
                dropIndex = col.indexAt(p.y)
                return
            }
        }
    }
    function drop() {
        if (dragCard && dropColumn)
            Store.moveCard(boardId, dragCard.id, dropColumn, dropIndex)
        dragCard = null
        dropColumn = ""
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.wide ? page.em : 0.5 * page.em
        spacing: 0.6 * page.em

        RowLayout {
            Layout.fillWidth: true
            spacing: 0.5 * page.em
            ToolButton { text: "‹"; font.pixelSize: page.em * 1.2; onClicked: page.back() }
            Rectangle { width: 0.8 * page.em; height: width; radius: width / 2; color: page.board.color || Theme.accent }
            Text { text: page.board.name || ""; font.bold: true; font.pixelSize: page.em * 1.15; color: Theme.text; elide: Text.ElideRight; Layout.fillWidth: true }
            TextField {
                visible: page.wide
                placeholderText: qsTr("Search cards")
                Layout.preferredWidth: 14 * page.em
                onTextChanged: page.search = text
            }
            Chip { text: qsTr("Mine"); checkable: true; checked: page.onlyMine; onClicked: page.onlyMine = !page.onlyMine }
            Chip { text: qsTr("Due soon"); checkable: true; checked: page.onlySoon; tint: Theme.soon; onClicked: page.onlySoon = !page.onlySoon }
            ToolButton { text: qsTr("+ Column"); onClicked: Store.addColumn(page.boardId, qsTr("New column")) }
        }
        TextField {
            visible: !page.wide
            Layout.fillWidth: true
            placeholderText: qsTr("Search cards")
            onTextChanged: page.search = text
        }

        // Phone: a tab per column.
        TabBar {
            id: tabs
            visible: !page.wide
            background: Rectangle { color: "transparent" }
            Layout.fillWidth: true
            currentIndex: Math.min(page.phoneColumn, Math.max(0, page.columns.length - 1))
            onCurrentIndexChanged: page.phoneColumn = currentIndex
            Repeater {
                model: page.columns
                TabButton {
                    id: tab
                    required property var modelData
                    text: modelData.name + " " + modelData.cards.length
                    width: implicitWidth
                    contentItem: Text {
                        text: tab.text
                        color: tab.checked ? Theme.accent : Theme.muted
                        font.weight: tab.checked ? Font.DemiBold : Font.Normal
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: "transparent"
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 3; color: tab.checked ? Theme.accent : "transparent" }
                    }
                }
            }
        }

        Flickable {
            id: strip
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: row.implicitWidth
            flickableDirection: Flickable.HorizontalFlick
            interactive: page.wide && !page.dragCard
            clip: true

            Row {
                id: row
                height: strip.height
                spacing: page.em
                Repeater {
                    id: columnsRepeater
                    model: page.columns
                    KanbanColumn {
                        required property var modelData
                        required property int index
                        em: page.em
                        boardId: page.boardId
                        column: modelData
                        cards: page.visibleCards(modelData.cards)
                        first: index === 0
                        last: index === page.columns.length - 1
                        visible: page.wide || index === tabs.currentIndex
                        width: page.wide ? 18 * page.em : strip.width
                        height: row.height
                        excludeId: page.dragCard ? page.dragCard.id : ""
                        dropIndicator: page.dragCard && page.dropColumn === modelData.id ? page.dropIndex : -1
                        onOpenCard: id => page.openCard(id)
                        onStartDrag: (card, pos) => { page.dragCard = card; page.dragTo(mapToItem(page, pos.x, pos.y)) }
                        onMoveDrag: pos => page.dragTo(mapToItem(page, pos.x, pos.y))
                        onEndDrag: page.drop()
                    }
                }
            }
        }
    }

    // The card being carried follows the finger or the mouse.
    Rectangle {
        visible: page.dragCard !== null
        x: ghostPos.x - width / 2
        y: ghostPos.y - height / 2
        width: 16 * page.em
        height: 2.6 * page.em
        radius: 0.4 * page.em
        color: Theme.surface
        border.color: Theme.accent
        border.width: 2
        rotation: -2
        opacity: 0.95
        property point ghostPos: page.lastPos
        Text { anchors.fill: parent; anchors.margins: 0.5 * page.em; text: page.dragCard ? page.dragCard.title : ""; elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter; font.bold: true; color: Theme.text }
    }
}
