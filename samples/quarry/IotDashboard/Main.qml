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
    readonly property bool wide: width >= 46 * em
    readonly property var pages: [qsTr("Dashboard"), qsTr("Explorer"), qsTr("Alerts"), qsTr("Settings")]
    readonly property var icons: ["📊", "🔎", "🔔", "⚙️"]
    property int page: Math.max(0, ["dashboard", "explorer", "alerts", "settings"].indexOf(startPage.toLowerCase()))
    readonly property int activeAlerts: Hub.alerts.filter(a => a.active).length

    function editTile(index, tile) { sheet.open(index, tile) }

    component NavButton: Rectangle {
        id: nav
        required property int index
        readonly property bool current: window.page === index
        implicitWidth: 4.6 * window.em
        implicitHeight: 3.4 * window.em
        radius: 0.7 * window.em
        color: current ? "#1e2a3a" : "transparent"
        Column {
            anchors.centerIn: parent
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: window.icons[nav.index]; font.pixelSize: window.em * 1.1 }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: window.pages[nav.index]; color: nav.current ? "#38bdf8" : "#94a3b8"; font.pixelSize: window.em * 0.7 }
        }
        Rectangle { // active alerts
            visible: nav.index === 2 && window.activeAlerts > 0
            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 0.3 * window.em
            width: 1.1 * window.em; height: width; radius: width / 2; color: "#ef4444"
            Text { anchors.centerIn: parent; text: window.activeAlerts; color: "white"; font.pixelSize: window.em * 0.65; font.bold: true }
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
            Rectangle {
                visible: !window.wide
                Layout.fillWidth: true
                Layout.preferredHeight: 3.6 * window.em
                color: "#131a24"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 0.1 * window.em
                    Repeater { model: 4; NavButton { Layout.fillWidth: true } }
                }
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
