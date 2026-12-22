// Music Player: albums, songs and podcasts. Wide: a sidebar, the page, the mini player under
// it. On a phone: the page, the mini player, and the nav bar along the bottom. Now Playing
// opens over everything.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1280
    height: 820
    visible: true
    title: qsTr("Music Player")
    color: Theme.bg

    FontMetrics { id: fm }
    Binding { target: Theme; property: "em"; value: fm.height }
    readonly property real em: Theme.em
    readonly property bool wide: width >= 44 * em
    property int page: 0           // 0 Albums, 1 Songs, 2 Podcasts, 3 Settings
    property bool nowOpen: false
    readonly property var pages: [qsTr("Albums"), qsTr("Songs"), qsTr("Podcasts"), qsTr("Settings")]
    readonly property var icons: ["disc-3", "music", "podcast", "settings"]

    palette.window: Theme.bg
    palette.windowText: Theme.ink
    palette.base: Theme.card
    palette.text: Theme.ink
    palette.button: Theme.raised
    palette.buttonText: Theme.ink
    palette.highlight: Theme.accent
    palette.highlightedText: "white"
    palette.light: Theme.raised
    palette.midlight: Theme.raised
    palette.mid: Theme.line
    palette.dark: Theme.bg
    palette.placeholderText: Theme.faint

    // The sidebar (wide).
    Rectangle {
        id: side
        visible: win.wide
        width: win.wide ? Math.min(16 * win.em, win.width * 0.22) : 0
        height: parent.height
        color: Theme.panel
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.line }
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.em
            spacing: 0.3 * Theme.em
            RowLayout {
                Layout.bottomMargin: Theme.em
                spacing: 0.7 * Theme.em
                Rectangle {
                    Layout.preferredWidth: 2.4 * win.em
                    Layout.preferredHeight: 2.4 * win.em
                    radius: 0.6 * win.em
                    color: Theme.accent
                    Text { anchors.centerIn: parent; text: "M"; color: "white"; font.pixelSize: 1.4 * win.em; font.weight: Font.Bold }
                }
                ColumnLayout {
                    spacing: 0
                    Text { text: qsTr("Player"); color: Theme.ink; font.pixelSize: 1.15 * win.em; font.weight: Font.DemiBold }
                    Text { text: qsTr("Music & podcasts"); color: Theme.muted; font.pixelSize: 0.8 * win.em }
                }
            }
            Repeater {
                model: win.pages.length
                Rectangle {
                    required property int index
                    Layout.fillWidth: true
                    implicitHeight: 2.8 * win.em
                    radius: 0.6 * win.em
                    color: win.page === index ? Theme.raised : navTap.pressed ? Theme.card : "transparent"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 0.9 * win.em
                        spacing: 0.8 * win.em
                        Icon { name: win.icons[parent.parent.index]; size: 1.2 * win.em; opacity: win.page === parent.parent.index ? 1 : 0.7 }
                        Text {
                            Layout.fillWidth: true
                            text: win.pages[parent.parent.index]
                            color: win.page === parent.parent.index ? Theme.ink : Theme.muted
                            font.weight: win.page === parent.parent.index ? Font.DemiBold : Font.Normal
                        }
                    }
                    TapHandler { id: navTap; onTapped: win.go(parent.index) }
                }
            }
            Item { Layout.fillHeight: true }
        }
    }

    // The page.
    StackLayout {
        x: side.width
        width: parent.width - side.width
        anchors.top: parent.top
        anchors.bottom: mini.top
        currentIndex: win.page
        AlbumsPage { compact: !win.wide }
        SongsPage { compact: !win.wide }
        PodcastsPage { compact: !win.wide }
        SettingsPage { compact: !win.wide }
    }

    MiniPlayer {
        id: mini
        x: side.width
        width: parent.width - side.width
        anchors.bottom: win.wide ? parent.bottom : nav.top
        compact: !win.wide
        onOpened: win.nowOpen = true
    }

    NavBar {
        id: nav
        visible: !win.wide
        height: win.wide ? 0 : implicitHeight
        anchors.bottom: parent.bottom
        width: parent.width
        em: win.em
        icons: ["💿", "🎵", "🎙", "⚙️"]
        labels: win.pages
        current: win.page
        accent: Theme.accent
        ink: Theme.muted
        surface: Theme.panel
        divider: Theme.line
        onPicked: i => win.go(i)
    }

    NowPlaying {
        anchors.fill: parent
        visible: win.nowOpen
        compact: !win.wide
        onClosed: win.nowOpen = false
    }

    Rectangle { // a note that comes and goes
        visible: Music.toast !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: (win.wide ? 7 : 10) * win.em
        width: Math.min(toastText.implicitWidth + 2 * win.em, parent.width - 2 * win.em)
        height: toastText.implicitHeight + win.em
        radius: height / 2
        color: Theme.raised
        border.color: Theme.line
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - 2 * win.em; horizontalAlignment: Text.AlignHCenter; text: Music.toast; color: Theme.ink; elide: Text.ElideRight }
    }

    // Choosing a page again goes back to its top (out of an album or a show).
    function go(i) {
        if (i === page) { if (i === 0) Music.openAlbum = -1; if (i === 2) Music.openShow = -1 }
        page = i
    }
    // Android's back: out of Now Playing, an album or a show.
    onClosing: close => {
        if (nowOpen) { nowOpen = false; close.accepted = false }
        else if (page === 0 && Music.openAlbum >= 0) { Music.openAlbum = -1; close.accepted = false }
        else if (page === 2 && Music.openShow >= 0) { Music.openShow = -1; close.accepted = false }
    }
}
