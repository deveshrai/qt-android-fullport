// Assistant: a chat assistant that runs on this device. Three layouts from one set of parts:
// - a phone: one page at a time (Chat, Chats, Model, Tools, Project) and a nav bar;
// - wide: the chats beside the chat, Model & tools in a drawer;
// - roomy: chats, the chat and the Model, Tools and Project panel, side by side.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1280
    height: 820
    visible: true
    title: qsTr("Assistant")
    color: Theme.bg

    FontMetrics { id: fm }
    Binding { target: Theme; property: "em"; value: fm.height }
    readonly property real em: Theme.em
    readonly property bool wide: width >= 44 * em
    readonly property bool roomy: width >= 74 * em
    property int page: 0                       // a phone's page
    readonly property real sideWidth: Math.min(18 * em, width * 0.3)
    readonly property real panelWidth: Math.min(24 * em, width * 0.32)

    // Dark throughout, whatever the system's theme.
    palette.window: Theme.bg
    palette.windowText: Theme.ink
    palette.base: Theme.card
    palette.alternateBase: Theme.panel
    palette.text: Theme.ink
    palette.button: Theme.raised
    palette.buttonText: Theme.ink
    palette.highlight: Theme.accent
    palette.highlightedText: "white"
    palette.light: Theme.raised
    palette.midlight: Theme.raised
    palette.mid: Theme.line
    palette.dark: Theme.bg
    palette.shadow: "black"
    palette.placeholderText: Theme.faint
    palette.toolTipBase: Theme.raised
    palette.toolTipText: Theme.ink

    Item {
        id: body
        anchors.fill: parent
        anchors.bottomMargin: win.wide ? 0 : nav.height

        Sessions {
            id: sessions
            visible: win.wide || win.page === 1
            x: 0
            width: win.wide ? win.sideWidth : body.width
            height: body.height
            onOpened: if (!win.wide) win.page = 0
        }
        Rectangle { visible: win.wide; x: win.sideWidth - 1; width: 1; height: body.height; color: Theme.line }
        ChatView {
            id: chat
            visible: win.wide || win.page === 0
            x: win.wide ? win.sideWidth : 0
            width: body.width - x - (win.roomy ? win.panelWidth : 0)
            height: body.height
            compact: !win.wide
            showPanelButton: win.wide && !win.roomy
            onPanelWanted: drawer.open()
        }
        Rectangle { visible: win.roomy; x: body.width - win.panelWidth; width: 1; height: body.height; color: Theme.line }
        Panel {
            id: panel
            objectName: "panel"
            parent: win.wide && !win.roomy ? drawer.contentItem : body
            visible: win.wide || win.page >= 2
            x: win.roomy ? body.width - win.panelWidth + 1 : 0
            width: win.roomy ? win.panelWidth - 1 : parent.width
            height: parent.height
            showTabs: win.wide
            onAsk: text => { chat.ask(text); drawer.close(); if (!win.wide) win.page = 0 }
            Binding on tab { when: !win.wide; value: Math.max(0, win.page - 2) }
        }
    }

    Drawer {
        id: drawer
        edge: Qt.RightEdge
        width: Math.min(26 * win.em, win.width * 0.85)
        height: win.height
        interactive: win.wide && !win.roomy
        // A popup covers the whole window, status bar included: start below it.
        topPadding: win.SafeArea.margins.top
        bottomPadding: win.SafeArea.margins.bottom
        background: Rectangle { color: Theme.panel }
    }

    NavBar {
        id: nav
        visible: !win.wide
        anchors.bottom: parent.bottom
        width: parent.width
        em: win.em
        icons: ["💬", "🗂", "🧠", "🛠", "📁"]
        labels: [qsTr("Chat"), qsTr("Chats"), qsTr("Model"), qsTr("Tools"), qsTr("Project")]
        current: win.page
        accent: Theme.sky
        ink: Theme.muted
        surface: Theme.panel
        divider: Theme.line
        onPicked: i => win.page = i
    }

    Rectangle { // a note that comes and goes: "Copied", "Using Qwen2.5 1.5B"
        visible: Assistant.toast !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: (win.wide ? 6 : 10) * win.em
        width: Math.min(toastText.implicitWidth + 2 * win.em, parent.width - 2 * win.em)
        height: toastText.implicitHeight + win.em
        radius: height / 2
        color: Theme.raised
        border.color: Theme.line
        Text {
            id: toastText
            anchors.centerIn: parent
            width: parent.width - 2 * win.em
            horizontalAlignment: Text.AlignHCenter
            text: Assistant.toast
            color: Theme.ink
            elide: Text.ElideMiddle
        }
    }
}
