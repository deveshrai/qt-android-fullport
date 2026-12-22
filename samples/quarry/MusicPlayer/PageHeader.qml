// A page's title, with room for actions on the right.
import QtQuick
import QtQuick.Layouts

RowLayout {
    property string title
    default property alias actions: more.data
    spacing: 0.6 * Theme.em
    Text { Layout.fillWidth: true; text: parent.title; color: Theme.ink; font.pixelSize: 1.9 * Theme.em; font.weight: Font.Bold; elide: Text.ElideRight }
    RowLayout { id: more; spacing: 0.5 * Theme.em }
}
