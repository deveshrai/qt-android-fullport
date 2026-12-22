// The window. Wide: a sidebar (Library, Albums, Duplicates, Settings) and the page. On a
// phone: the page, and the navigation bar along the bottom. The viewer opens over both.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PhotoOrganizer

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("Photo Organizer")
    color: "white"
    palette.window: "white"
    palette.windowText: "#111827"
    palette.base: "white"
    palette.alternateBase: "#f9fafb"
    palette.text: "#111827"
    palette.button: "#f3f4f6"
    palette.buttonText: "#111827"
    palette.highlight: "#2563eb"
    palette.highlightedText: "white"
    palette.placeholderText: "#9ca3af"
    palette.mid: "#d1d5db"
    palette.midlight: "#e5e7eb"
    palette.dark: "#9ca3af"
    palette.light: "white"
    palette.shadow: "#9ca3af"
    palette.brightText: "white"
    palette.toolTipBase: "#111827"
    palette.toolTipText: "white"
    palette.link: "#2563eb"

    property string startPage: ""
    property int startAlbum: 0
    property int startView: 0
    property bool startDetails: false
    property bool startDups: false

    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 40 * em // an unfolded Fold or a tablet: ~49 em on Android
    readonly property var pages: [qsTr("Library"), qsTr("Albums"), qsTr("Duplicates"), qsTr("Settings")]
    readonly property var icons: ["images", "book-image", "copy", "settings"]
    property int page: Math.max(0, ["library", "albums", "duplicates", "settings"].indexOf(startPage.toLowerCase()))

    // "1 photo", "3 photos" (qsTr's %n needs a translation file for its plurals).
    function photos(n) { return n === 1 ? qsTr("1 photo") : qsTr("%1 photos").arg(n) }
    function showToast(text) { toast.text = text; toast.opacity = 1; toastTimer.restart() }
    function openAlbum(index) { Library.scope = index; page = 0 }
    function pickAlbum(ids) { picker.ids = ids; picker.open() }

    Component.onCompleted: {
        if (startAlbum > 0) openAlbum(startAlbum - 1)
        if (startView > 0) viewer.show(Library.idAt(startView - 1), startDetails)
        if (startDups) { page = 2; Library.findDuplicates() }
    }
    Connections { target: Library; function onToast(text) { window.showToast(text) } }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // The sidebar.
        Rectangle {
            visible: window.wide
            Layout.fillHeight: true
            Layout.preferredWidth: 13 * window.em
            color: "#f9fafb"
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#e5e7eb" }
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 0.75 * window.em
                spacing: 0.25 * window.em
                RowLayout {
                    spacing: 0.6 * window.em
                    Layout.bottomMargin: 0.8 * window.em
                    Image { source: "icons/app-icon.svg"; sourceSize: Qt.size(2 * window.em * Screen.devicePixelRatio, 2 * window.em * Screen.devicePixelRatio); Layout.preferredWidth: 2 * window.em; Layout.preferredHeight: 2 * window.em }
                    ColumnLayout {
                        spacing: 0
                        Text { text: qsTr("Photos"); font.pixelSize: 0.95 * window.em; font.bold: true; color: "#111827" }
                        Text { text: Library.note; color: "#6b7280"; font.pixelSize: 0.6 * window.em; elide: Text.ElideRight; Layout.fillWidth: true }
                    }
                }
                Repeater {
                    model: window.pages.length
                    Rectangle {
                        required property int index
                        readonly property bool on: window.page === index
                        Layout.fillWidth: true
                        implicitHeight: 2.4 * window.em
                        radius: 0.5 * window.em
                        color: on ? "#e0e7ff" : side.pressed ? "#f3f4f6" : "transparent"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 0.7 * window.em
                            spacing: 0.7 * window.em
                            Icon { name: window.icons[parent.parent.index]; color: parent.parent.on ? "#1e3a8a" : "#374151"; size: 1.15 * window.em }
                            Text { text: window.pages[parent.parent.index]; color: parent.parent.on ? "#1e3a8a" : "#374151"; font.weight: parent.parent.on ? Font.DemiBold : Font.Normal; Layout.fillWidth: true }
                        }
                        TapHandler { id: side; onTapped: { if (parent.index === 0) Library.scope = -1; window.page = parent.index } }
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: window.page
                LibraryPage { em: window.em; wide: window.wide; onOpen: id => viewer.show(id, false); onPickAlbum: ids => window.pickAlbum(ids); onGoSettings: window.page = 3 }
                AlbumsPage { em: window.em; wide: window.wide; onOpenAlbum: index => window.openAlbum(index) }
                DuplicatesPage { em: window.em; wide: window.wide }
                SettingsPage { em: window.em; wide: window.wide }
            }
            NavBar {
                visible: !window.wide
                Layout.fillWidth: true
                em: window.em
                icons: window.icons
                labels: window.pages
                current: window.page
                onPicked: index => { if (index === 0) Library.scope = -1; window.page = index }
            }
        }
    }

    Viewer { id: viewer; anchors.fill: parent; em: window.em; wide: window.wide; onPickAlbum: ids => window.pickAlbum(ids) }
    AlbumPicker { id: picker; em: window.em; onAdded: text => window.showToast(text) }

    Rectangle {
        id: toast
        property alias text: toastText.text
        opacity: 0
        visible: opacity > 0
        z: 10
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: window.wide ? 1.5 * window.em : 5 * window.em
        width: Math.min(toastText.implicitWidth + 2 * window.em, parent.width - 2 * window.em)
        height: toastText.implicitHeight + window.em
        radius: height / 2
        color: "#111827"
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - 2 * window.em; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; color: "white" }
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Timer { id: toastTimer; interval: 2600; onTriggered: toast.opacity = 0 }
    }
}
