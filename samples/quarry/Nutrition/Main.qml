// The window: a navigation rail on a wide screen, a bar along the bottom on a phone.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("Nutrition")
    color: "#f4f8f5"
    // Light everywhere: every role set, so a dark system theme can't leak in.
    palette.window: "#f4f8f5"
    palette.windowText: "#1f2d27"
    palette.base: "white"
    palette.alternateBase: "#f0f5f2"
    palette.text: "#1f2d27"
    palette.button: "#e8f0eb"
    palette.buttonText: "#1f2d27"
    palette.highlight: "#16a34a"
    palette.highlightedText: "white"
    palette.placeholderText: "#93a39a"
    palette.mid: "#c9d6ce"
    palette.midlight: "#dfe8e2"
    palette.dark: "#16a34a"
    palette.light: "white"
    palette.shadow: "#9fb0a6"
    palette.toolTipBase: "#1f2d27"
    palette.toolTipText: "white"
    palette.brightText: "white"
    palette.link: "#15803d"

    property string startPage: ""
    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 48 * em
    readonly property var pages: [qsTr("Today"), qsTr("History"), qsTr("Plan"), qsTr("Foods"), qsTr("Goals")]
    readonly property var icons: ["🍽️", "📈", "📅", "🍎", "🎯"]
    property int page: Math.max(0, ["today", "history", "plan", "foods", "goals"].indexOf(startPage.toLowerCase()))

    component NavButton: Rectangle {
        id: nav
        required property int index
        property bool vertical: true
        readonly property bool current: window.page === index
        implicitWidth: vertical ? 4.6 * window.em : 0
        implicitHeight: vertical ? 3.6 * window.em : 3.2 * window.em
        radius: 0.7 * window.em
        color: current ? "#dcfce7" : "transparent"
        Column {
            anchors.centerIn: parent
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: window.icons[nav.index]; color: nav.current ? "#15803d" : "#6b7c73"; font.pixelSize: window.em * 1.1 }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: window.pages[nav.index]; color: nav.current ? "#15803d" : "#6b7c73"; font.pixelSize: window.em * 0.7; font.bold: nav.current }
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
            color: "white"
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#e3ebe6" }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                y: window.em
                spacing: 0.4 * window.em
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "🥗"; font.pixelSize: window.em * 1.6 }
                Item { width: 1; height: 0.5 * window.em }
                Repeater { model: 5; NavButton {} }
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
                TodayPage { em: window.em }
                HistoryPage { em: window.em }
                PlanPage { em: window.em }
                FoodsPage { em: window.em }
                GoalsPage { em: window.em }
            }
            Rectangle {
                visible: !window.wide
                Layout.fillWidth: true
                Layout.preferredHeight: 3.6 * window.em
                color: "white"
                Rectangle { width: parent.width; height: 1; color: "#e3ebe6" }
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 0.2 * window.em
                    Repeater { model: 5; NavButton { vertical: false; Layout.fillWidth: true } }
                }
            }
        }
    }
}
