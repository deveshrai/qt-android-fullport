// Duplicates: files that are the same photo, byte for byte, wherever they are. The
// original (the shortest name) is kept; the others go to the trash unless ticked.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PhotoOrganizer

Item {
    id: page
    property real em: 16
    property bool wide: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.wide ? 1.5 * page.em : 0.75 * page.em
        spacing: 0.8 * page.em

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text { text: qsTr("Duplicates"); color: "#111827"; font.pixelSize: (page.wide ? 1.4 : 1.25) * page.em; font.bold: true }
                Text { text: Library.dupsNote || qsTr("Look for files that are the same photo."); color: "#6b7280"; font.pixelSize: 0.75 * page.em; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
            ActionButton { em: page.em; enabled: !Library.dupsBusy; icon: "search-check"; text: Library.dupsBusy ? qsTr("Looking…") : page.wide ? qsTr("Look for copies") : qsTr("Look"); onClicked: Library.findDuplicates() }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 0.6 * page.em
            border.color: "#e5e7eb"
            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: 1
                clip: true
                model: Library.dups
                section.property: "group"
                delegate: Rectangle {
                    id: row
                    required property var modelData
                    required property int index
                    width: list.width
                    height: 4 * page.em
                    color: modelData.original ? "#f9fafb" : "white"
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#f3f4f6" }
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 0.5 * page.em
                        spacing: 0.7 * page.em
                        Image {
                            Layout.preferredWidth: 3 * page.em
                            Layout.preferredHeight: 3 * page.em
                            source: Library.thumb(row.modelData.id)
                            sourceSize: Qt.size(320, 320)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Text { text: row.modelData.file; color: "#111827"; elide: Text.ElideMiddle; Layout.fillWidth: true }
                            Text { text: row.modelData.size + (row.modelData.original ? qsTr(" · the original") : ""); color: "#6b7280"; font.pixelSize: 0.75 * page.em }
                        }
                        CheckBox {
                            text: page.wide ? qsTr("Keep") : ""
                            checked: row.modelData.keep
                            onToggled: Library.setKeep(row.index, checked)
                        }
                    }
                }
            }
            Text {
                visible: list.count === 0
                anchors.centerIn: parent
                width: parent.width - 2 * page.em
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: "#9ca3af"
                text: Library.dupsBusy ? qsTr("Comparing files…") : qsTr("Nothing to show yet.")
            }
        }

        ActionButton {
            visible: Library.dups.length > 0
            Layout.alignment: Qt.AlignRight
            em: page.em
            danger: true
            icon: "trash-2"
            text: qsTr("Move the unticked to the trash")
            onClicked: Library.trashDuplicates()
        }
    }
}
