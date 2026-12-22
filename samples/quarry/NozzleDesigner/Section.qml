// A card with a heading in small capitals, its contents below.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: section
    property string title
    default property alias content: column.data
    implicitHeight: column.implicitHeight + 2 * Theme.em
    radius: 0.7 * Theme.em
    color: Theme.card
    border.color: Theme.line
    ColumnLayout {
        id: column
        x: Theme.em
        y: Theme.em
        width: parent.width - 2 * Theme.em
        spacing: 0.6 * Theme.em
        Text {
            text: section.title.toUpperCase()
            color: Theme.accent
            font.pixelSize: 0.78 * Theme.em
            font.weight: Font.Bold
            font.letterSpacing: 0.1 * Theme.em
        }
    }
}
