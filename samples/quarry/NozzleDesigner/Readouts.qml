// Readings in a card: a label on the left, the number on the right.
import QtQuick
import QtQuick.Layouts

Section {
    id: card
    property var rows: []
    property string empty
    Text { visible: card.rows.length === 0 && card.empty.length > 0; Layout.fillWidth: true; wrapMode: Text.Wrap; text: card.empty; color: Theme.muted }
    Repeater {
        model: card.rows
        RowLayout {
            required property var modelData
            Layout.fillWidth: true
            spacing: 0.4 * Theme.em
            Text { Layout.fillWidth: true; text: modelData.label; color: Theme.muted; elide: Text.ElideRight }
            Text { text: modelData.value; color: modelData.warn ? Theme.warn : Theme.ink; font.family: "monospace"; font.weight: Font.Bold }
            Text { visible: modelData.unit.length > 0; text: modelData.unit; color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
        }
    }
}
