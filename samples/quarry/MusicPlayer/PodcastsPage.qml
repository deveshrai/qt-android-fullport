// The shows followed, a field to follow another by its feed, and one show, opened over
// them, with its episodes.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: page
    property bool compact: false

    // The shows.
    Flickable {
        visible: Music.openShow < 0
        anchors.fill: parent
        contentHeight: showsCol.implicitHeight + 2 * Theme.em
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: showsCol
            x: page.compact ? Theme.em : 2 * Theme.em
            y: Theme.em
            width: parent.width - 2 * x
            spacing: Theme.em
            PageHeader {
                Layout.fillWidth: true
                title: qsTr("Podcasts")
                PillButton { text: page.compact ? "" : qsTr("Refresh"); icon: "refresh-cw"; onClicked: Music.refreshFeeds() }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 0.5 * Theme.em
                TextField {
                    id: feed
                    Layout.fillWidth: true
                    placeholderText: qsTr("Paste a podcast's feed address")
                    placeholderTextColor: Theme.faint
                    color: Theme.ink
                    leftPadding: Theme.em
                    implicitHeight: 2.6 * Theme.em
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                    onAccepted: follow()
                    function follow() { if (text.trim() !== "") { Music.addFeed(text); text = "" } }
                    background: Rectangle { radius: height / 2; color: Theme.card; border.color: feed.activeFocus ? Theme.accent : Theme.line }
                }
                PillButton { text: qsTr("Follow"); icon: "plus"; filled: true; onClicked: feed.follow() }
            }
            Text { visible: Music.fetching; text: qsTr("Reading the feed…"); color: Theme.muted }
            GridLayout {
                id: tiles
                Layout.fillWidth: true
                columns: Math.max(page.compact ? 2 : 3, Math.floor(showsCol.width / ((page.compact ? 9.5 : 11) * Theme.em)))
                readonly property real tileWidth: (showsCol.width - (columns - 1) * columnSpacing) / columns
                columnSpacing: 0.8 * Theme.em
                rowSpacing: 0.8 * Theme.em
                Repeater {
                    model: Music.shows
                    Column {
                        id: tile
                        required property var modelData
                        Layout.preferredWidth: tiles.tileWidth
                        Layout.maximumWidth: tiles.tileWidth
                        Layout.alignment: Qt.AlignTop
                        spacing: 0.35 * Theme.em
                        Cover { width: parent.width; height: width; source: tile.modelData.cover; tint: tile.modelData.tint; letters: tile.modelData.letters }
                        Text { width: parent.width; text: tile.modelData.title; color: Theme.ink; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Text { width: parent.width; text: tile.modelData.meta; color: tile.modelData.meta.indexOf("new") >= 0 ? Theme.accent : Theme.muted; font.pixelSize: 0.85 * Theme.em }
                        TapHandler { onTapped: Music.openShow = tile.modelData.index }
                    }
                }
            }
            Text {
                visible: Music.shows.length === 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Follow a show by its feed address: most podcast sites give it under RSS.")
                color: Theme.muted
            }
        }
    }

    // One show.
    Flickable {
        visible: Music.openShow >= 0
        anchors.fill: parent
        contentHeight: showCol.implicitHeight + 2 * Theme.em
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: showCol
            readonly property var s: Music.show
            x: page.compact ? Theme.em : 2 * Theme.em
            y: Theme.em
            width: parent.width - 2 * x
            spacing: Theme.em
            RowLayout {
                Layout.fillWidth: true
                PillButton { text: qsTr("Podcasts"); icon: "arrow-left"; onClicked: Music.openShow = -1 }
                Item { Layout.fillWidth: true }
                PillButton { text: qsTr("Unfollow"); textColor: Theme.accent; onClicked: Music.unsubscribe() }
            }
            GridLayout {
                Layout.fillWidth: true
                columns: page.compact ? 1 : 2
                columnSpacing: 1.8 * Theme.em
                rowSpacing: Theme.em
                Cover {
                    Layout.preferredWidth: page.compact ? Math.min(showCol.width, 13 * Theme.em) : 12 * Theme.em
                    Layout.preferredHeight: Layout.preferredWidth
                    Layout.alignment: page.compact ? Qt.AlignHCenter : Qt.AlignTop
                    source: showCol.s.cover || ""
                    tint: showCol.s.tint || "#f43f5e"
                    letters: showCol.s.letters || ""
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignBottom
                    spacing: 0.3 * Theme.em
                    Text { text: qsTr("PODCAST"); color: Theme.muted; font.pixelSize: 0.75 * Theme.em; font.weight: Font.DemiBold }
                    Text { Layout.fillWidth: true; text: showCol.s.title || ""; color: Theme.ink; font.pixelSize: (page.compact ? 1.9 : 2.6) * Theme.em; font.weight: Font.Bold; wrapMode: Text.Wrap }
                    Text { Layout.fillWidth: true; text: showCol.s.author || ""; color: Theme.ink; font.pixelSize: 1.1 * Theme.em; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Text { Layout.fillWidth: true; text: showCol.s.description || ""; color: Theme.muted; wrapMode: Text.Wrap; maximumLineCount: 4; elide: Text.ElideRight }
                }
            }
            Repeater {
                model: showCol.s.episodes || []
                EpisodeRow {
                    required property var modelData
                    Layout.fillWidth: true
                    episode: modelData
                }
            }
        }
    }
}
