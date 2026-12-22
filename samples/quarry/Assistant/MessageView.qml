// One message: who wrote it (with the model and its speed), then its blocks: text, code
// (with Copy and Save), tool calls and their results, or what went wrong.
import QtQuick
import QtQuick.Layouts

Item {
    id: msg
    required property bool mine
    required property string who
    required property string meta
    required property var blocks
    required property bool streaming
    signal saveCode(string text, string lang)

    implicitHeight: row.implicitHeight + 1.2 * Theme.em

    RowLayout {
        id: row
        width: parent.width
        spacing: 0.8 * Theme.em
        Rectangle { // the avatar
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 2.2 * Theme.em
            Layout.preferredHeight: 2.2 * Theme.em
            radius: 0.6 * Theme.em
            gradient: Gradient {
                GradientStop { position: 0; color: msg.mine ? Theme.raised : Theme.accent }
                GradientStop { position: 1; color: msg.mine ? Theme.raised : Theme.sky }
            }
            Text {
                anchors.centerIn: parent
                text: msg.mine ? "🙂" : msg.who === "Planner" ? "🗺" : msg.who === "Reviewer" ? "🔍" : "🤖"
                font.pixelSize: 1.05 * Theme.em
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0.45 * Theme.em
            RowLayout {
                Layout.fillWidth: true
                spacing: 0.5 * Theme.em
                Text { text: msg.who; color: Theme.ink; font.weight: Font.DemiBold }
                Text {
                    Layout.fillWidth: true
                    text: msg.meta
                    color: Theme.faint
                    font.pixelSize: 0.8 * Theme.em
                    elide: Text.ElideRight
                }
            }
            Repeater {
                model: msg.blocks
                delegate: Loader {
                    id: block
                    required property var modelData
                    Layout.fillWidth: true
                    sourceComponent: modelData.kind === 0 ? prose : modelData.kind === 1 ? code
                                   : modelData.kind === 4 ? problem : card
                }
            }
            Text { // still writing, and nothing to show yet
                visible: msg.streaming && msg.blocks.length === 0
                text: "…"
                color: Theme.muted
                font.pixelSize: 1.3 * Theme.em
            }
        }
    }

    Component {
        id: prose
        TextEdit { // selectable, as a chat's text should be
            text: parent ? parent.modelData.text : ""
            textFormat: TextEdit.MarkdownText
            readOnly: true
            selectByMouse: !Qt.platform.os.startsWith("android")
            wrapMode: TextEdit.Wrap
            color: Theme.ink
            selectionColor: Theme.accent
            onLinkActivated: link => Qt.openUrlExternally(link)
        }
    }
    Component {
        id: code
        Rectangle {
            readonly property var b: parent ? parent.modelData : ({})
            implicitHeight: codeCol.implicitHeight
            radius: 0.5 * Theme.em
            color: Theme.code
            border.color: Theme.line
            ColumnLayout {
                id: codeCol
                width: parent.width
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 0.8 * Theme.em
                    Layout.rightMargin: 0.3 * Theme.em
                    Text { text: b.lang || "code"; color: Theme.faint; font.pixelSize: 0.8 * Theme.em; Layout.fillWidth: true }
                    PillButton { filled: false; text: qsTr("Copy"); implicitHeight: 2 * Theme.em; border.width: 0; onClicked: Assistant.copy(b.text) }
                    PillButton { filled: false; text: qsTr("Save"); implicitHeight: 2 * Theme.em; border.width: 0; onClicked: msg.saveCode(b.text, b.lang || "") }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line }
                Flickable { // long lines scroll sideways, not wrapped
                    Layout.fillWidth: true
                    Layout.preferredHeight: codeText.implicitHeight + 1.4 * Theme.em
                    contentWidth: codeText.implicitWidth + 1.6 * Theme.em
                    flickableDirection: Flickable.HorizontalFlick
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true
                    Text {
                        id: codeText
                        x: 0.8 * Theme.em
                        y: 0.7 * Theme.em
                        text: b.text
                        color: "#d7dcf0"
                        font.family: Qt.platform.os === "android" ? "Droid Sans Mono" : "Menlo"
                        font.pixelSize: 0.85 * Theme.em
                        textFormat: Text.PlainText
                    }
                }
            }
        }
    }
    Component {
        id: card // a tool call, or its result
        Rectangle {
            readonly property var b: parent ? parent.modelData : ({})
            readonly property bool isCall: b.kind === 2
            implicitHeight: cardCol.implicitHeight + 1.2 * Theme.em
            radius: 0.5 * Theme.em
            color: isCall ? Theme.callBg : Theme.resultBg
            border.color: isCall ? Theme.callLine : Theme.resultLine
            RowLayout {
                id: cardRow
                x: 0.7 * Theme.em
                y: 0.6 * Theme.em
                width: parent.width - 1.4 * Theme.em
                spacing: 0.6 * Theme.em
                Text { Layout.alignment: Qt.AlignTop; text: isCall ? "🔧" : b.text.startsWith("Error:") ? "⚠️" : "✅"; font.pixelSize: 0.9 * Theme.em }
                ColumnLayout {
                    id: cardCol
                    Layout.fillWidth: true
                    spacing: 0.2 * Theme.em
                    Text {
                        Layout.fillWidth: true
                        text: (isCall ? qsTr("Calling %1") : qsTr("Result of %1")).arg(b.title)
                        color: Theme.ink
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                    }
                    Text {
                        Layout.fillWidth: true
                        text: b.text
                        color: Theme.muted
                        font.family: Qt.platform.os === "android" ? "Droid Sans Mono" : "Menlo"
                        font.pixelSize: 0.82 * Theme.em
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 14
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                }
            }
        }
    }
    Component {
        id: problem
        Rectangle {
            implicitHeight: problemText.implicitHeight + 1.2 * Theme.em
            radius: 0.5 * Theme.em
            color: "#2a1215"
            border.color: "#6b2129"
            Text {
                id: problemText
                x: 0.8 * Theme.em
                y: 0.6 * Theme.em
                width: parent.width - 1.6 * Theme.em
                text: parent.parent ? parent.parent.modelData.text : ""
                color: "#fecaca"
                wrapMode: Text.Wrap
            }
        }
    }
}
