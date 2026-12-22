// Every song in one list, searched by title, artist or album.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: page
    property bool compact: false
    spacing: 0.6 * Theme.em
    PageHeader {
        Layout.fillWidth: true
        Layout.leftMargin: (page.compact ? 1 : 2) * Theme.em
        Layout.rightMargin: Layout.leftMargin
        Layout.topMargin: Theme.em
        title: qsTr("Songs")
    }
    TextField {
        id: search
        Layout.fillWidth: true
        Layout.leftMargin: (page.compact ? 1 : 2) * Theme.em
        Layout.rightMargin: Layout.leftMargin
        placeholderText: qsTr("Search by title, artist or album")
        placeholderTextColor: Theme.faint
        color: Theme.ink
        leftPadding: Theme.em
        implicitHeight: 2.6 * Theme.em
        text: Music.search
        onTextEdited: Music.search = text
        inputMethodHints: Qt.ImhNoPredictiveText
        background: Rectangle { radius: height / 2; color: Theme.card; border.color: search.activeFocus ? Theme.accent : Theme.line }
    }
    ListView {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.leftMargin: (page.compact ? 0.4 : 1.4) * Theme.em
        Layout.rightMargin: Layout.leftMargin
        clip: true
        model: Music.songs
        boundsBehavior: Flickable.StopAtBounds
        delegate: TrackRow {
            required property var modelData
            required property int index
            width: ListView.view.width
            item: modelData
            showCover: true
            onClicked: Music.playSong(index)
        }
        ScrollBar.vertical: ScrollBar {}
        Text {
            visible: list.count === 0
            anchors.centerIn: parent
            text: Music.search ? qsTr("No song matches “%1”.").arg(Music.search) : qsTr("No songs yet.")
            color: Theme.muted
        }
    }
}
