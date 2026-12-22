// The conversation: its title (and the Plan, do, review switch), the messages, and the
// composer. Empty, it says what the assistant can do.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Dialogs

Rectangle {
    id: chat
    property bool compact: false     // a phone: less around the edges
    property bool showPanelButton: false
    signal panelWanted()
    color: Theme.bg

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // The header.
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: (chat.compact ? 1 : 1.6) * Theme.em
            Layout.rightMargin: (chat.compact ? 0.6 : 1.2) * Theme.em
            Layout.preferredHeight: 3.6 * Theme.em
            spacing: 0.6 * Theme.em
            Text {
                Layout.fillWidth: true
                text: Assistant.chatTitle
                color: Theme.ink
                font.pixelSize: 1.1 * Theme.em
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Rectangle {
                visible: Assistant.projectMode && !chat.compact
                implicitWidth: projRow.implicitWidth + 1.2 * Theme.em
                implicitHeight: 2 * Theme.em
                radius: height / 2
                color: Theme.resultBg
                RowLayout {
                    id: projRow
                    anchors.centerIn: parent
                    Icon { name: "folder-code"; size: Theme.em }
                    Text { text: qsTr("Project assistant"); color: Theme.good; font.pixelSize: 0.85 * Theme.em; font.weight: Font.DemiBold }
                }
            }
            Text { text: chat.compact ? qsTr("Plan") : qsTr("Plan, do, review"); color: Theme.muted; font.pixelSize: 0.85 * Theme.em }
            Toggle { checked: Assistant.agents; onToggled: on => Assistant.agents = on }
            PillButton {
                visible: chat.showPanelButton
                filled: false
                text: qsTr("Model & tools")
                implicitHeight: 2.2 * Theme.em
                onClicked: chat.panelWanted()
            }
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line }

        // The messages.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ListView {
                id: list
                anchors.fill: parent
                anchors.leftMargin: (chat.compact ? 0.8 : 1.6) * Theme.em
                anchors.rightMargin: (chat.compact ? 0.8 : 1.6) * Theme.em
                topMargin: Theme.em
                bottomMargin: Theme.em
                clip: true
                model: Assistant.messages
                spacing: 0.4 * Theme.em
                boundsBehavior: Flickable.StopAtBounds
                delegate: MessageView {
                    width: ListView.view.width
                    onSaveCode: (text, lang) => { saveDialog.code = text; saveDialog.selectedFile = Assistant.codeFileName(lang); saveDialog.open() }
                }
                // Follows the answer as it's written, unless the person has scrolled up.
                property bool following: true
                onMovementEnded: following = atYEnd
                onContentHeightChanged: if (following) Qt.callLater(positionViewAtEnd)
                onCountChanged: { following = true; Qt.callLater(positionViewAtEnd) }
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            }
            ColumnLayout { // nothing said yet
                visible: list.count === 0
                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * Theme.em, 28 * Theme.em)
                spacing: 0.6 * Theme.em
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 3.6 * Theme.em
                    Layout.preferredHeight: 3.6 * Theme.em
                    radius: 0.9 * Theme.em
                    gradient: Gradient {
                        GradientStop { position: 0; color: Theme.accent }
                        GradientStop { position: 1; color: Theme.sky }
                    }
                    Icon { anchors.centerIn: parent; name: "sparkles"; size: 1.8 * Theme.em }
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Ask anything. It runs here, on this device.")
                    color: Theme.ink
                    font.pixelSize: 1.2 * Theme.em
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("It can call tools (a calculator, the clock, web pages, files in a project, MCP servers) and streams its answer as it writes.")
                    color: Theme.muted
                    wrapMode: Text.Wrap
                }
                Text {
                    visible: !Assistant.ready
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("First, download a model in the Model tab (0.5B is the quickest to try).")
                    color: Theme.warn
                    wrapMode: Text.Wrap
                }
            }
        }

        // The composer.
        Rectangle {
            Layout.fillWidth: true
            Layout.margins: (chat.compact ? 0.6 : 1.2) * Theme.em
            Layout.topMargin: 0
            implicitHeight: composeRow.implicitHeight + 1.2 * Theme.em
            radius: 0.9 * Theme.em
            color: Theme.panel
            border.color: Theme.line
            RowLayout {
                id: composeRow
                anchors.fill: parent
                anchors.margins: 0.6 * Theme.em
                spacing: 0.6 * Theme.em
                ScrollView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(Math.max(input.implicitHeight, 2.6 * Theme.em), 8 * Theme.em)
                    TextArea {
                        id: input
                        placeholderText: qsTr("Message the assistant")
                        placeholderTextColor: Theme.faint
                        color: Theme.ink
                        selectionColor: Theme.accent
                        wrapMode: TextArea.Wrap
                        background: null
                        // Enter sends; Shift+Enter starts a new line (on a keyboard).
                        Keys.onReturnPressed: event => {
                            if (event.modifiers & Qt.ShiftModifier || Qt.inputMethod.visible) { event.accepted = false; return }
                            chat.send()
                        }
                    }
                }
                Rectangle {
                    Layout.alignment: Qt.AlignBottom
                    Layout.preferredWidth: 2.8 * Theme.em
                    Layout.preferredHeight: 2.8 * Theme.em
                    radius: 0.7 * Theme.em
                    color: Assistant.busy ? Theme.bad : Theme.accent
                    opacity: Assistant.busy || input.text.trim() !== "" ? 1 : 0.5
                    Icon { anchors.centerIn: parent; name: Assistant.busy ? "square" : "arrow-up"; size: 1.2 * Theme.em }
                    TapHandler { onTapped: Assistant.busy ? Assistant.stop() : chat.send() }
                }
            }
        }
    }

    function send() {
        if (Assistant.busy || input.text.trim() === "") return
        Assistant.send(input.text)
        input.text = ""
    }
    function ask(text) {
        if (!Assistant.busy) Assistant.send(text)
    }

    FileDialog {
        id: saveDialog
        property string code
        title: qsTr("Save the code")
        fileMode: FileDialog.SaveFile
        onAccepted: Assistant.saveCode(code, selectedFile)
    }
}
