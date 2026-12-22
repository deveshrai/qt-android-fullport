// The window: a navigation rail on a wide screen, a bar along the bottom on a phone; a toast
// when an alert starts.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("IoT Dashboard")
    color: "#0f141c"
    palette.window: "#0f141c"
    palette.windowText: "#e2e8f0"
    palette.base: "#18202c"
    palette.alternateBase: "#1c2533"
    palette.text: "#e2e8f0"
    palette.button: "#222c3b"
    palette.buttonText: "#e2e8f0"
    palette.highlight: "#38bdf8"
    palette.highlightedText: "#0f141c"
    palette.placeholderText: "#64748b"
    palette.mid: "#334155"
    palette.midlight: "#334155"
    palette.dark: "#38bdf8"
    palette.light: "#e2e8f0"
    palette.shadow: "black"
    palette.toolTipBase: "#222c3b"
    palette.toolTipText: "#e2e8f0"
    palette.brightText: "white"
    palette.link: "#38bdf8"

    property string startPage: ""
    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 40 * em // an unfolded Fold or a tablet: ~49 em on Android
    readonly property var pages: [qsTr("Dashboard"), qsTr("Explorer"), qsTr("Alerts"), qsTr("Settings")]
    readonly property var icons: ["📊", "🔎", "🔔", "⚙️"]
    property int page: Math.max(0, ["dashboard", "explorer", "alerts", "settings"].indexOf(startPage.toLowerCase()))
    readonly property int activeAlerts: Hub.alerts.filter(a => a.active).length

    function editTile(index, tile) { sheet.open(index, tile) }

    // A destination on the rail (wide): its icon in a pill when current, its name below.
    component NavButton: Item {
        id: nav
        required property int index
        readonly property bool current: window.page === index
        implicitWidth: 4.6 * window.em
        implicitHeight: 3.3 * window.em
        Rectangle {
            id: pill
            anchors.horizontalCenter: parent.horizontalCenter
            width: 3.4 * window.em
            height: 1.75 * window.em
            radius: height / 2
            color: nav.current ? "#1e3a52" : "transparent"
            Text { anchors.centerIn: parent; text: window.icons[nav.index]; font.pixelSize: window.em * 1.05; opacity: nav.current ? 1 : 0.7 }
            Rectangle { // active alerts
                visible: nav.index === 2 && window.activeAlerts > 0
                x: parent.width / 2 + 0.35 * window.em; y: -0.15 * window.em
                width: 0.95 * window.em; height: width; radius: width / 2; color: "#ef4444"
                Text { anchors.centerIn: parent; text: window.activeAlerts; color: "white"; font.pixelSize: window.em * 0.6; font.bold: true }
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: pill.bottom
            anchors.topMargin: 0.2 * window.em
            text: window.pages[nav.index]
            color: nav.current ? "#38bdf8" : "#94a3b8"
            font.pixelSize: window.em * 0.66
            font.weight: nav.current ? Font.DemiBold : Font.Normal
        }
        TapHandler { onTapped: window.page = nav.index }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            visible: window.wide
            Layout.fillHeight: true
            Layout.preferredWidth: 5.6 * window.em
            color: "#131a24"
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                y: window.em
                spacing: 0.4 * window.em
                Repeater { model: 4; NavButton {} }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            // The connection, always in view.
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: statusRow.implicitHeight + 0.8 * window.em
                color: "#131a24"
                RowLayout {
                    id: statusRow
                    anchors.fill: parent
                    anchors.leftMargin: window.em; anchors.rightMargin: window.em
                    Rectangle { width: 0.6 * window.em; height: width; radius: width / 2; color: Hub.online ? "#22c55e" : "#f59e0b" }
                    Text { text: Hub.status; color: "#94a3b8"; elide: Text.ElideRight; Layout.fillWidth: true }
                }
            }
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: window.page
                DashboardPage { em: window.em; onEdit: (i, t) => window.editTile(i, t) }
                ExplorerPage { em: window.em; onMakeTile: t => { window.editTile(-1, t) } }
                AlertsPage { em: window.em }
                SettingsPage { em: window.em }
            }
            NavBar {
                visible: !window.wide
                Layout.fillWidth: true
                em: window.em
                accent: "#38bdf8"
                ink: "#94a3b8"
                surface: "#131a24"
                divider: "#1f2937"
                icons: window.icons
                labels: window.pages
                badges: [0, 0, window.activeAlerts, 0]
                current: window.page
                onPicked: index => window.page = index
            }
        }
    }

    TileSheet { id: sheet; em: window.em }

    // A toast when an alert starts.
    Rectangle {
        id: toast
        property string text
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - (window.wide ? 1 : 4.6) * window.em
        width: Math.min(parent.width - 2 * window.em, toastText.implicitWidth + 2 * window.em)
        height: toastText.implicitHeight + window.em
        radius: 0.6 * window.em
        color: "#7f1d1d"
        opacity: 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - 2 * window.em; text: "🔔 " + toast.text; color: "white"; wrapMode: Text.Wrap }
        Timer { id: toastTimer; interval: 5000; onTriggered: toast.opacity = 0 }
        TapHandler { onTapped: { toast.opacity = 0; window.page = 2 } }
    }
    Connections {
        target: Hub
        function onAlert(title, message) { toast.text = message; toast.opacity = 1; toastTimer.restart() }
    }
}
