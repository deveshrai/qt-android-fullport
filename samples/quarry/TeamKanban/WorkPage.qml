// My work: every card I'm on across all boards (not in a board's last column), by when it's due.
import QtQuick
import QtQuick.Layouts

Item {
    id: page
    required property real em
    signal openCard(string board, string card)
    readonly property var groups: Store.revision >= 0 ? Store.myWork() : null

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: content
            x: page.em
            y: page.em
            width: Math.min(parent.width - 2 * page.em, 44 * page.em)
            spacing: 0.5 * page.em
            Text { text: qsTr("My work"); font.pixelSize: page.em * 1.3; font.bold: true; color: Theme.text }
            Text { text: qsTr("Cards with %1 on them, across your boards.").arg(Store.me); color: Theme.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
            Text { visible: page.groups.length === 0; text: qsTr("Nothing on your plate."); color: Theme.muted }
            Repeater {
                model: page.groups
                ColumnLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.topMargin: 0.5 * page.em
                    spacing: 0.4 * page.em
                    Text {
                        text: modelData.group + "  " + modelData.cards.length
                        font.bold: true
                        color: modelData.group === qsTr("Overdue") ? Theme.late : Theme.text
                    }
                    Repeater {
                        model: modelData.cards
                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: row.implicitHeight + page.em
                            radius: 0.45 * page.em
                            color: Theme.surface
                            border.color: Theme.line
                            RowLayout {
                                id: row
                                anchors.fill: parent
                                anchors.margins: 0.5 * page.em
                                Rectangle { width: 0.35 * page.em; Layout.fillHeight: true; radius: width / 2; color: modelData.boardColor }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Text { text: modelData.title; color: Theme.text; wrapMode: Text.Wrap; Layout.fillWidth: true }
                                    Text { text: modelData.boardName + " · " + modelData.columnName; color: Theme.muted; font.pixelSize: page.em * 0.7 }
                                }
                                Text {
                                    visible: modelData.due !== ""
                                    text: Qt.formatDate(new Date(modelData.due + "T00:00:00"), "d MMM")
                                    color: modelData.dueState === "late" ? Theme.late : modelData.dueState === "soon" ? Theme.soon : Theme.muted
                                }
                            }
                            TapHandler { onTapped: page.openCard(modelData.boardId, modelData.id) }
                        }
                    }
                }
            }
        }
    }
}
