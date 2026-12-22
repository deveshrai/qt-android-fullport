// The window: navigation (a rail on a wide screen, a tab bar on a phone) and the pages.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1200
    height: 780
    visible: true
    title: qsTr("Team Kanban")
    color: Theme.background
    // A light design everywhere: the Basic style would follow a dark system theme, so every
    // palette role is set (sliders and switches use midlight).
    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.surface
    palette.text: Theme.text
    palette.button: "#e5e7eb"
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: "white"
    palette.placeholderText: Theme.muted
    palette.mid: Theme.line
    palette.light: Theme.surface
    palette.midlight: "#e5e7eb"
    palette.shadow: "#9ca3af"
    palette.alternateBase: "#f9fafb"
    palette.toolTipBase: "#1f2328"
    palette.toolTipText: "white"
    palette.brightText: "white"
    palette.link: Theme.accent
    palette.dark: "#9ca3af"

    property string startPage: ""
    property string startBoard: ""
    // Sizes follow the font, not pixels: Android's text is larger per window than a desktop's.
    readonly property real em: fm.height
    readonly property bool wide: width >= 40 * em // an unfolded Fold or a tablet: ~49 em on Android
    property int page: 0          // 0 boards, 1 board, 2 my work, 3 settings
    property string boardId: ""

    FontMetrics { id: fm }

    function openBoard(id) { boardId = id; page = 1 }
    function openCard(board, card) { openBoard(board); panel.openCard(board, card) }
    function toast(text) { toastText.text = text; toastBox.opacity = 1; toastTimer.restart() }

    Component.onCompleted: {
        if (startPage === "work") page = 2
        else if (startPage === "settings") page = 3
        const b = Store.boards().find(x => x.name === startBoard)
        if (b) openBoard(b.id)
    }

    GridLayout {
        anchors.fill: parent
        flow: window.wide ? GridLayout.LeftToRight : GridLayout.TopToBottom
        rowSpacing: 0
        columnSpacing: 0

        // Navigation: a rail on a wide screen (a NavBar under the pages on a phone, below).
        Rectangle {
            visible: window.wide
            Layout.preferredWidth: window.wide ? 9 * window.em : -1
            Layout.fillWidth: !window.wide
            Layout.fillHeight: window.wide
            Layout.preferredHeight: window.wide ? -1 : 2.6 * window.em
            Layout.row: window.wide ? 0 : 1
            Layout.column: 0
            color: Theme.nav

            GridLayout {
                anchors.fill: parent
                anchors.margins: window.wide ? 0.6 * window.em : 0.2 * window.em
                flow: window.wide ? GridLayout.TopToBottom : GridLayout.LeftToRight
                rowSpacing: 0.3 * window.em
                columnSpacing: 0.2 * window.em

                Text {
                    visible: window.wide
                    text: qsTr("Team Kanban")
                    color: "white"
                    font.bold: true
                    font.pixelSize: fm.font.pixelSize * 1.2
                    Layout.bottomMargin: 0.8 * window.em
                    Layout.leftMargin: 0.4 * window.em
                }
                Repeater {
                    model: [qsTr("Boards"), qsTr("My work"), qsTr("Settings")]
                    delegate: Rectangle {
                        required property string modelData
                        required property int index
                        readonly property int target: index === 0 ? 0 : index + 1
                        readonly property bool current: window.page === target || (index === 0 && window.page === 1)
                        Layout.fillWidth: true
                        Layout.preferredHeight: 2.2 * window.em
                        radius: 0.4 * window.em
                        color: current ? Qt.rgba(1, 1, 1, 0.14) : "transparent"
                        Text {
                            anchors.centerIn: window.wide ? undefined : parent
                            anchors.verticalCenter: parent.verticalCenter
                            x: window.wide ? 0.6 * window.em : 0
                            text: parent.modelData
                            color: parent.current ? "white" : "#c7c9f5"
                            font.weight: parent.current ? Font.DemiBold : Font.Normal
                        }
                        TapHandler { onTapped: window.page = parent.target }
                    }
                }
                Item { Layout.fillHeight: window.wide; visible: window.wide }
            }
        }

        NavBar {
            visible: !window.wide
            Layout.fillWidth: true
            Layout.row: 1
            Layout.column: 0
            em: window.em
            accent: Theme.accent
            icons: ["📋", "✅", "⚙️"]
            labels: [qsTr("Boards"), qsTr("My work"), qsTr("Settings")]
            current: window.page <= 1 ? 0 : window.page - 1
            onPicked: index => window.page = index === 0 ? 0 : index + 1
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.row: 0
            Layout.column: window.wide ? 1 : 0
            currentIndex: window.page

            BoardsPage { em: window.em; wide: window.wide; onOpen: id => window.openBoard(id) }
            BoardPage {
                em: window.em
                wide: window.wide
                boardId: window.boardId
                onBack: window.page = 0
                onOpenCard: id => panel.openCard(window.boardId, id)
                onToast: text => window.toast(text)
            }
            WorkPage { em: window.em; onOpenCard: (board, card) => window.openCard(board, card) }
            SettingsPage { em: window.em; boardId: window.boardId; onToast: text => window.toast(text) }
        }
    }

    CardPanel {
        id: panel
        em: window.em
        width: window.wide ? Math.min(30 * window.em, window.width * 0.6) : window.width
        height: window.height
    }

    Rectangle {
        id: toastBox
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: window.wide ? window.em : 4.6 * window.em
        width: Math.min(toastText.implicitWidth + 2 * window.em, window.width - 2 * window.em)
        height: toastText.implicitHeight + window.em
        radius: 0.5 * window.em
        color: "#1f2328"
        opacity: 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - window.em; color: "white"; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter }
        Timer { id: toastTimer; interval: 3500; onTriggered: toastBox.opacity = 0 }
    }
}
