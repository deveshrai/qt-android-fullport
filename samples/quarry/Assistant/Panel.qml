// The Model, Tools and Project pages: beside the chat when there's room, in a drawer when
// there's less, and pages of their own on a phone (tabs hidden; the nav bar chooses).
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Dialogs

Rectangle {
    id: panel
    property int tab: 0
    property bool showTabs: true
    signal ask(string text)       // a suggested question, to send in the chat
    color: Theme.panel

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        SectionTabs {
            visible: panel.showTabs
            Layout.fillWidth: true
            em: Theme.em
            labels: [qsTr("Model"), qsTr("Tools"), qsTr("Project")]
            current: panel.tab
            accent: Theme.sky
            ink: Theme.muted
            surface: Theme.panel
            divider: Theme.line
            onPicked: i => panel.tab = i
        }
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: panel.tab
            Page2 { ModelPage {} }
            Page2 { ToolsPage {} }
            Page2 { ProjectPage { onAsk: t => panel.ask(t) } }
        }
    }

    // A page that scrolls, with margins.
    component Page2: Flickable {
        default property alias content: holder.data
        contentHeight: holder.childrenRect.height + 2 * Theme.em
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {}
        Item {
            id: holder
            x: Theme.em
            y: Theme.em
            width: parent.width - 2 * Theme.em
        }
    }

    component ModelPage: ColumnLayout {
        width: parent ? parent.width : 0
        spacing: 0.8 * Theme.em
        Heading { text: qsTr("Engine") }
        Segments {
            Layout.fillWidth: true
            labels: [qsTr("Built in"), qsTr("Ollama"), qsTr("Server")]
            current: Assistant.engine
            onPicked: i => Assistant.engine = i
        }
        Repeater { // the built-in engine's models
            model: Assistant.engine === 0 ? Assistant.models : []
            Rectangle {
                id: mcard
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: mcol.implicitHeight + 1.6 * Theme.em
                radius: 0.7 * Theme.em
                color: modelData.active ? Theme.accentSoft : Theme.card
                border.color: modelData.active ? Theme.accent : Theme.line
                ColumnLayout {
                    id: mcol
                    x: 0.9 * Theme.em
                    y: 0.8 * Theme.em
                    width: parent.width - 1.8 * Theme.em
                    spacing: 0.4 * Theme.em
                    RowLayout {
                        Text { Layout.fillWidth: true; text: mcard.modelData.name; color: Theme.ink; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Text { text: mcard.modelData.size; color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
                    }
                    Text { Layout.fillWidth: true; text: mcard.modelData.detail; color: Theme.muted; font.pixelSize: 0.88 * Theme.em; wrapMode: Text.Wrap }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0.6 * Theme.em
                        Rectangle { // download progress
                            visible: mcard.modelData.state === 1
                            Layout.fillWidth: true
                            height: 0.4 * Theme.em
                            radius: height / 2
                            color: Theme.raised
                            Rectangle { width: parent.width * mcard.modelData.progress; height: parent.height; radius: parent.radius; color: Theme.sky }
                        }
                        Text {
                            visible: mcard.modelData.state === 1
                            text: Math.round(mcard.modelData.progress * 100) + "%"
                            color: Theme.muted
                            font.pixelSize: 0.85 * Theme.em
                        }
                        Item { Layout.fillWidth: true; visible: mcard.modelData.state !== 1 }
                        Text {
                            visible: mcard.modelData.active
                            text: qsTr("In use")
                            color: Theme.ink
                            font.weight: Font.DemiBold
                        }
                        PillButton {
                            visible: !mcard.modelData.active
                            text: mcard.modelData.state === 2 ? qsTr("Use") : mcard.modelData.state === 1 ? qsTr("Stop") : qsTr("Download")
                            filled: mcard.modelData.state !== 1
                            onClicked: Assistant.modelAction(mcard.index)
                        }
                    }
                }
            }
        }
        Text {
            visible: Assistant.engine === 0
            Layout.fillWidth: true
            text: qsTr("GGUF models, run in the app by llama.cpp (no server, nothing sent anywhere). Kept in %1").arg(Assistant.modelsDir)
            color: Theme.faint
            font.pixelSize: 0.8 * Theme.em
            wrapMode: Text.WrapAnywhere
        }
        // A server's address and model.
        Text {
            visible: Assistant.engine !== 0
            Layout.fillWidth: true
            text: Assistant.engine === 1 ? qsTr("Ollama on this computer or your network")
                                         : qsTr("Any OpenAI-compatible server, such as llama.cpp's llama-server or LM Studio")
            color: Theme.muted
            wrapMode: Text.Wrap
        }
        Field {
            visible: Assistant.engine !== 0
            Layout.fillWidth: true
            text: Assistant.serverUrl
            placeholderText: "http://127.0.0.1:11434"
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
            onEditingFinished: Assistant.serverUrl = text
        }
        Field {
            visible: Assistant.engine !== 0
            Layout.fillWidth: true
            text: Assistant.serverModel
            placeholderText: qsTr("model name")
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            onEditingFinished: Assistant.serverModel = text
        }
        PillButton {
            visible: Assistant.engine !== 0
            Layout.fillWidth: true
            filled: false
            icon: "plug"
            text: qsTr("Test the connection")
            onClicked: { forceActiveFocus(); Assistant.testServer() }
        }
        Text {
            visible: Assistant.engine !== 0 && text !== ""
            Layout.fillWidth: true
            text: Assistant.serverStatus
            color: text.startsWith("Connected:") ? Theme.good : Theme.muted
            wrapMode: Text.Wrap
        }
        Item { Layout.preferredHeight: 0.5 * Theme.em }
        Text { text: qsTr("Temperature %1").arg(Assistant.temperature.toFixed(1)); color: Theme.ink }
        Slider {
            id: temp
            Layout.fillWidth: true
            from: 0; to: 1.5; stepSize: 0.1
            value: Assistant.temperature
            onMoved: Assistant.temperature = value
            background: Rectangle {
                x: temp.leftPadding; y: temp.topPadding + temp.availableHeight / 2 - height / 2
                width: temp.availableWidth; height: 0.3 * Theme.em; radius: height / 2; color: Theme.raised
                Rectangle { width: temp.visualPosition * parent.width; height: parent.height; radius: parent.radius; color: Theme.sky }
            }
            handle: Rectangle {
                x: temp.leftPadding + temp.visualPosition * (temp.availableWidth - width)
                y: temp.topPadding + temp.availableHeight / 2 - height / 2
                width: 1.3 * Theme.em; height: width; radius: width / 2
                color: Theme.sky; border.color: Theme.bg; border.width: 3
            }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Lower is steadier (better for tools and code); higher is more varied.")
            color: Theme.faint
            font.pixelSize: 0.8 * Theme.em
            wrapMode: Text.Wrap
        }
    }

    component ToolsPage: ColumnLayout {
        width: parent ? parent.width : 0
        spacing: 0.6 * Theme.em
        Heading { text: qsTr("Tools the model can call") }
        Repeater {
            model: Assistant.tools
            Rectangle {
                id: trow
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: tcol.implicitHeight + 1.2 * Theme.em
                radius: 0.6 * Theme.em
                color: Theme.card
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 0.6 * Theme.em
                    anchors.leftMargin: 0.9 * Theme.em
                    spacing: 0.6 * Theme.em
                    ColumnLayout {
                        id: tcol
                        Layout.fillWidth: true
                        spacing: 0.15 * Theme.em
                        RowLayout {
                            Text {
                                Layout.fillWidth: true
                                text: trow.modelData.name
                                color: Theme.ink
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Text { text: trow.modelData.source; color: Theme.faint; font.pixelSize: 0.75 * Theme.em }
                        }
                        Text { Layout.fillWidth: true; text: trow.modelData.detail; color: Theme.muted; font.pixelSize: 0.82 * Theme.em; wrapMode: Text.Wrap }
                    }
                    Toggle { checked: trow.modelData.on; onToggled: on => Assistant.setTool(trow.modelData.name, on) }
                }
            }
        }
        Item { Layout.preferredHeight: 0.5 * Theme.em }
        Heading { text: qsTr("MCP servers") }
        Text {
            Layout.fillWidth: true
            text: Assistant.canSpawn ? qsTr("Their tools join the model's. An HTTP address (http://…/mcp, and a token after a space if it needs one), or a command to start.")
                                     : qsTr("Their tools join the model's. An HTTP address: http://…/mcp, and a token after a space if it needs one.")
            color: Theme.muted
            font.pixelSize: 0.85 * Theme.em
            wrapMode: Text.Wrap
        }
        Repeater {
            model: Assistant.servers
            Rectangle {
                id: srow
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: scol.implicitHeight + 1.2 * Theme.em
                radius: 0.6 * Theme.em
                color: Theme.card
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 0.6 * Theme.em
                    anchors.leftMargin: 0.9 * Theme.em
                    ColumnLayout {
                        id: scol
                        Layout.fillWidth: true
                        spacing: 0.1 * Theme.em
                        Text { Layout.fillWidth: true; text: srow.modelData.name; color: Theme.ink; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Text {
                            Layout.fillWidth: true
                            text: qsTr("%1 · %n tool(s)", "", srow.modelData.tools).arg(srow.modelData.address)
                            color: Theme.muted
                            font.pixelSize: 0.8 * Theme.em
                            elide: Text.ElideMiddle
                        }
                    }
                    PillButton { filled: false; text: qsTr("Remove"); implicitHeight: 2.1 * Theme.em; onClicked: Assistant.removeServer(srow.index) }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 0.5 * Theme.em
            Field {
                id: address
                Layout.fillWidth: true
                placeholderText: Assistant.canSpawn ? qsTr("http://…/mcp, or a command") : "http://…/mcp"
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onAccepted: add()
                function add() { if (text.trim() !== "") { Assistant.addServer(text); text = "" } }
            }
            PillButton { text: qsTr("Add"); icon: "plus"; onClicked: address.add() }
        }
        Text {
            visible: text !== ""
            Layout.fillWidth: true
            text: Assistant.mcpStatus
            color: text.startsWith("Connected") ? Theme.good : Theme.muted
            wrapMode: Text.Wrap
        }
    }

    component ProjectPage: ColumnLayout {
        id: project
        signal ask(string text)
        width: parent ? parent.width : 0
        spacing: 0.7 * Theme.em
        Heading { text: qsTr("Project assistant") }
        Text {
            Layout.fillWidth: true
            text: qsTr("Point it at a folder: it reads the files there (and nothing else) to answer about the code.")
            color: Theme.muted
            wrapMode: Text.Wrap
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 2.8 * Theme.em
            radius: 0.6 * Theme.em
            color: Theme.card
            border.color: Theme.line
            Text {
                anchors.fill: parent
                anchors.margins: 0.8 * Theme.em
                verticalAlignment: Text.AlignVCenter
                text: Assistant.projectDir === "" ? qsTr("No folder") : Assistant.projectDir
                color: Assistant.projectDir === "" ? Theme.faint : Theme.ink
                elide: Text.ElideLeft
            }
        }
        PillButton {
            Layout.fillWidth: true
            filled: false
            icon: "folder-open"
            text: qsTr("Choose a folder")
            onClicked: folderDialog.open()
        }
        RowLayout {
            spacing: 0.7 * Theme.em
            Toggle { checked: Assistant.projectMode; onToggled: on => Assistant.projectMode = on }
            Text { text: qsTr("Answer about this project"); color: Theme.ink }
        }
        Text { Layout.fillWidth: true; text: Assistant.projectSummary; color: Theme.muted; wrapMode: Text.Wrap }
        Heading { visible: Assistant.projectMode; text: qsTr("Try") }
        Repeater {
            model: Assistant.projectMode ? [qsTr("What does this project do?"), qsTr("Find the TODOs and say which matter most"),
                                            qsTr("Suggest tests for the main module")] : []
            PillButton {
                required property string modelData
                Layout.fillWidth: true
                filled: false
                icon: "corner-down-right"
                text: modelData
                active: !Assistant.busy
                onClicked: project.ask(modelData)
            }
        }
        FolderDialog {
            id: folderDialog
            title: qsTr("Choose the project folder")
            onAccepted: Assistant.chooseProject(selectedFolder)
        }
    }
}
