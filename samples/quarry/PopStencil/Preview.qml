// The picture as the view shows it (the original, its subject, the pop art), or the
// stencils side by side; a welcome before there's a picture.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PopStencil

Rectangle {
    id: preview
    property real em: 16
    readonly property var kinds: ["original", "subject", "pop"]
    color: "#0b0a0f"
    radius: 0.9 * em
    border.color: "#1f1e25"
    clip: true

    Image {
        id: picture
        anchors.fill: parent
        anchors.margins: 1.4 * preview.em
        visible: Studio.hasPicture && Studio.view < 3
        fillMode: Image.PreserveAspectFit
        cache: false
        sourceSize: Qt.size(Math.max(1, width * Screen.devicePixelRatio), Math.max(1, height * Screen.devicePixelRatio))
        source: visible ? "image://pop/" + preview.kinds[Studio.view] + "/" + Studio.revision : ""
    }

    ListView {
        id: stencils
        anchors.fill: parent
        anchors.margins: 1.4 * preview.em
        visible: Studio.hasPicture && Studio.view === 3
        orientation: ListView.Horizontal
        spacing: 1.2 * preview.em
        model: visible ? Studio.layers : []
        boundsBehavior: Flickable.StopAtBounds
        delegate: Rectangle {
            id: card
            required property var modelData
            required property int index
            readonly property real sheetHeight: Math.max(2 * preview.em, stencils.height - 4.4 * preview.em)
            height: stencils.height
            width: Math.min(stencils.width, Math.max(10 * preview.em, sheetHeight * Studio.stencilAspect + 1.4 * preview.em))
            radius: 0.9 * preview.em
            color: "#16151b"
            border.color: "#26252c"
            Image {
                id: sheet
                x: 0.7 * preview.em
                y: 0.7 * preview.em
                width: parent.width - 1.4 * preview.em
                height: card.sheetHeight - 0.7 * preview.em
                fillMode: Image.PreserveAspectFit
                cache: false
                sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
                source: "image://pop/stencil/" + card.index + "/" + Studio.revision
            }
            RowLayout {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 0.8 * preview.em
                spacing: 0.6 * preview.em
                Rectangle {
                    width: 1.2 * preview.em
                    height: width
                    radius: width / 2
                    color: card.modelData.paint
                    border.color: "#55545c"
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: card.modelData.heading; color: "white"; font.weight: Font.Bold }
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: card.modelData.note; color: "#9b99a8"; font.pixelSize: 0.85 * preview.em }
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * preview.em, 30 * preview.em)
        visible: !Studio.hasPicture && !Studio.busy
        spacing: 1 * preview.em
        Logo { Layout.alignment: Qt.AlignHCenter; size: 4 * preview.em }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Open a picture to begin")
            color: "white"
            font.pixelSize: 1.4 * preview.em
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("A person, a pet, a building, a burger: the subject is found for you, turned into pop art, and traced into stencils you can cut and spray.")
            color: "#9b99a8"
        }
        PopButton {
            Layout.alignment: Qt.AlignHCenter
            em: preview.em
            primary: false
            text: qsTr("Try the sample picture")
            onClicked: Studio.openSample()
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: Studio.busy
        color: Qt.rgba(0.04, 0.04, 0.06, Studio.hasPicture ? 0.7 : 1)
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 0.8 * preview.em
            BusyIndicator { Layout.alignment: Qt.AlignHCenter; running: Studio.busy; palette.dark: "#ff3d8b" }
            Text { Layout.alignment: Qt.AlignHCenter; text: Studio.busyText; color: "white" }
        }
    }
}
