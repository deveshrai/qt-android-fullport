// The chats: the app's name, New chat, every chat kept (newest first), and what's
// answering.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: side
    signal opened()     // a chat was chosen (a phone then shows it)
    color: Theme.panel

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.em
        spacing: 0.8 * Theme.em

        RowLayout {
            spacing: 0.7 * Theme.em
            Rectangle {
                Layout.preferredWidth: 2.6 * Theme.em
                Layout.preferredHeight: 2.6 * Theme.em
                radius: 0.7 * Theme.em
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.accent }
                    GradientStop { position: 1; color: Theme.sky }
                }
                Icon { anchors.centerIn: parent; name: "sparkles"; size: 1.4 * Theme.em }
            }
            ColumnLayout {
                spacing: 0
                Text { text: qsTr("Assistant"); color: Theme.ink; font.pixelSize: 1.15 * Theme.em; font.weight: Font.DemiBold }
                Text { text: qsTr("runs on this device"); color: Theme.muted; font.pixelSize: 0.8 * Theme.em }
            }
        }
        PillButton {
            Layout.fillWidth: true
            text: qsTr("New chat")
            icon: "square-pen"
            active: !Assistant.busy
            onClicked: { Assistant.newChat(); side.opened() }
        }
        Heading { text: qsTr("Chats") }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 0.2 * Theme.em
            model: Assistant.sessions
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                id: row
                required property var modelData
                readonly property bool current: modelData.id === Assistant.session
                width: ListView.view.width
                implicitHeight: rowLayout.implicitHeight + 1.0 * Theme.em
                radius: 0.5 * Theme.em
                color: current ? Theme.raised : press.pressed ? Theme.card : "transparent"
                RowLayout {
                    id: rowLayout
                    anchors.fill: parent
                    anchors.leftMargin: 0.7 * Theme.em
                    anchors.rightMargin: 0.3 * Theme.em
                    spacing: 0.5 * Theme.em
                    Text { text: "💬"; font.pixelSize: 0.9 * Theme.em; opacity: 0.7 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text {
                            Layout.fillWidth: true
                            text: row.modelData.title
                            color: Theme.ink
                            font.weight: row.current ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }
                        Text { text: row.modelData.when; color: Theme.faint; font.pixelSize: 0.75 * Theme.em }
                    }
                    Item {
                        Layout.preferredWidth: 2.2 * Theme.em
                        Layout.preferredHeight: 2.2 * Theme.em
                        visible: row.current && !Assistant.busy
                        Text { anchors.centerIn: parent; text: "🗑"; font.pixelSize: 0.95 * Theme.em; opacity: 0.75 }
                        TapHandler { onTapped: Assistant.removeSession(row.modelData.id) }
                    }
                }
                TapHandler { id: press; onTapped: { Assistant.openSession(row.modelData.id); side.opened() } }
            }
            Text {
                visible: list.count === 0
                width: parent.width
                text: qsTr("Your chats are kept here.")
                color: Theme.faint
                wrapMode: Text.Wrap
            }
        }
        Rectangle { // what's answering
            Layout.fillWidth: true
            implicitHeight: statusRow.implicitHeight + 1.2 * Theme.em
            radius: 0.6 * Theme.em
            color: Theme.card
            RowLayout {
                id: statusRow
                anchors.fill: parent
                anchors.margins: 0.6 * Theme.em
                spacing: 0.6 * Theme.em
                Rectangle {
                    width: 0.6 * Theme.em; height: width; radius: width / 2
                    color: Assistant.busy ? Theme.warn : Assistant.ready ? Theme.good : Theme.faint
                }
                Text {
                    Layout.fillWidth: true
                    text: Assistant.status
                    color: Theme.muted
                    font.pixelSize: 0.85 * Theme.em
                    elide: Text.ElideRight
                }
            }
        }
    }
}
