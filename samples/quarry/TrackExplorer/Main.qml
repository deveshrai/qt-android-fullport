// The window. Wide: the activities in a sidebar, the activity beside them, its map, profile
// and numbers. Narrow: tabs along the bottom (Activities, Map, 3D, Settings).
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TrackExplorer

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: Library.summary.name ? Library.summary.name + qsTr(" · Track Explorer") : qsTr("Track Explorer")
    color: "#f8fafc"
    palette.window: "#f8fafc"
    palette.windowText: "#0f172a"
    palette.base: "white"
    palette.alternateBase: "#f1f5f9"
    palette.text: "#0f172a"
    palette.button: "#e2e8f0"
    palette.buttonText: "#0f172a"
    palette.highlight: "#ea580c"
    palette.highlightedText: "white"
    palette.placeholderText: "#94a3b8"
    palette.mid: "#cbd5e1"
    palette.midlight: "#e2e8f0"
    palette.dark: "#ea580c"
    palette.light: "white"
    palette.shadow: "#94a3b8"
    palette.toolTipBase: "#0f172a"
    palette.toolTipText: "white"
    palette.brightText: "white"
    palette.link: "#c2410c"

    property string startPage: ""
    property int startOpen: 0
    property real startCursor: -1
    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 56 * em
    // Pages: 0 activities, 1 map (the activity), 2 3D, 3 settings.
    property int page: Math.max(0, ["activities", "map", "3d", "settings"].indexOf(startPage.toLowerCase()))
    property int cursor: -1

    Component.onCompleted: {
        if (Library.activities.length)
            Library.open(Math.max(0, startOpen - 1))
        if (startCursor >= 0)
            cursor = Library.nearest(startCursor)
        if (wide && page === 0) page = 1
    }
    Connections { target: Library; function onCurrentChanged() { window.cursor = -1 } }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        ActivityList {
            visible: window.wide
            em: window.em
            Layout.preferredWidth: 20 * window.em
            Layout.fillHeight: true
            onOpened: if (window.page === 0 || window.page === 3) window.page = 1
            onShowSettings: window.page = 3
        }
        Rectangle { visible: window.wide; Layout.fillHeight: true; width: 1; color: "#e2e8f0" }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            // Wide: map or 3D, as tabs above the activity.
            TabBar {
                visible: window.wide && window.page !== 3
                palette.dark: "#e2e8f0"  // Basic draws unchecked tabs in dark, with brightText
                palette.brightText: "#475569"
                Layout.fillWidth: true
                currentIndex: window.page === 2 ? 1 : 0
                TabButton { text: qsTr("Map"); onClicked: window.page = 1 }
                TabButton { text: qsTr("3D"); onClicked: window.page = 2 }
            }
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: window.page
                ActivityList { em: window.em; showSettingsButton: false; onOpened: window.page = 1 }
                MapPage { em: window.em; cursor: window.cursor; onCursorMoved: c => window.cursor = c }
                TerrainPage { em: window.em; cursor: window.cursor; active: window.page === 2 }
                SettingsPage { em: window.em }
            }
            TabBar {
                visible: !window.wide
                Layout.fillWidth: true
                position: TabBar.Footer
                palette.dark: "#e2e8f0"
                palette.brightText: "#475569"
                currentIndex: window.page
                TabButton { text: qsTr("Activities"); onClicked: window.page = 0 }
                TabButton { text: qsTr("Map"); onClicked: window.page = 1 }
                TabButton { text: qsTr("3D"); onClicked: window.page = 2 }
                TabButton { text: qsTr("Settings"); onClicked: window.page = 3 }
            }
        }
    }
}
