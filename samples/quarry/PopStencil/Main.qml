// The window. Wide: the settings in a sidebar beside the picture. On a phone: the picture
// with its views as tabs along the top, the settings below it, and Export along the bottom.
import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PopStencil

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("Pop Stencil")
    color: "#0e0d12"
    palette.window: "#0e0d12"
    palette.windowText: "#f4f3f7"
    palette.base: "#16151b"
    palette.alternateBase: "#1a191f"
    palette.text: "#f4f3f7"
    palette.button: "#212027"
    palette.buttonText: "#f4f3f7"
    palette.highlight: "#ff3d8b"
    palette.highlightedText: "white"
    palette.placeholderText: "#6f6d7a"
    palette.mid: "#34333b"
    palette.midlight: "#2a2931"
    palette.dark: "#ff3d8b"
    palette.light: "#26252c"
    palette.shadow: "black"
    palette.brightText: "white"
    palette.toolTipBase: "#26252c"
    palette.toolTipText: "white"
    palette.link: "#ff8a3d"

    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 44 * em
    readonly property var views: [qsTr("Original"), qsTr("Subject"), qsTr("Pop art"), qsTr("Stencils")]

    function showToast(text) { toast.text = text; toast.opacity = 1; toastTimer.restart() }
    Connections { target: Studio; function onMessage(text) { window.showToast(text) } }

    FileDialog {
        id: openDialog
        title: qsTr("Open a picture")
        nameFilters: [qsTr("Pictures (*.jpg *.jpeg *.png *.webp *.bmp *.gif)"), qsTr("All files (*)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        onAccepted: Studio.open(selectedFile)
    }
    FileDialog {
        id: svgDialog
        title: qsTr("Export SVG")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "svg"
        nameFilters: [qsTr("SVG pictures (*.svg)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        selectedFile: currentFolder + "/" + Studio.suggestedName
        onAccepted: Studio.exportSvg(selectedFile)
    }
    FolderDialog {
        id: stencilDialog
        title: qsTr("Export stencils into a folder")
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        onAccepted: Studio.exportStencils(selectedFolder)
    }

    component ModelStatus: RowLayout {
        spacing: 0.6 * window.em
        Rectangle {
            width: 0.7 * window.em
            height: width
            radius: width / 2
            color: Studio.modelReady ? "#3ddc97" : "#ffb347"
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: Studio.modelStatus
            color: "#9b99a8"
            font.pixelSize: 0.85 * window.em
        }
    }
    component Info: Text {
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        text: Studio.info
        color: "#9b99a8"
    }
    component ExportStencils: PopButton {
        em: window.em
        primary: false
        text: qsTr("Export stencils…")
        enabled: Studio.layers.length > 0
        onClicked: stencilDialog.open()
    }
    component ExportSvg: PopButton {
        em: window.em
        text: qsTr("Export SVG")
        enabled: Studio.layers.length > 0
        onClicked: svgDialog.open()
    }

    // ---- Wide: sidebar and picture ----
    RowLayout {
        anchors.fill: parent
        visible: window.wide
        spacing: 0
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 21 * window.em
            color: "#16151b"
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#24232a" }
            Flickable {
                anchors.fill: parent
                contentHeight: side.implicitHeight + 3 * window.em
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                ColumnLayout {
                    id: side
                    x: 1.6 * window.em
                    y: 1.6 * window.em
                    width: parent.width - 3.2 * window.em
                    spacing: 0.8 * window.em
                    RowLayout {
                        spacing: 0.8 * window.em
                        Logo { size: 2.8 * window.em }
                        ColumnLayout {
                            spacing: 0
                            Text { text: qsTr("Pop Stencil"); color: "white"; font.pixelSize: 1.5 * window.em; font.weight: Font.Bold }
                            Text { text: qsTr("Photo → pop art → stencil"); color: "#9b99a8" }
                        }
                    }
                    PopButton {
                        Layout.fillWidth: true
                        Layout.topMargin: 0.4 * window.em
                        em: window.em
                        text: qsTr("Open a picture…")
                        onClicked: openDialog.open()
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideMiddle
                        text: Studio.hasPicture ? Studio.fileName : qsTr("No picture yet")
                        color: "#9b99a8"
                    }
                    Controls { Layout.fillWidth: true; em: window.em }
                    ModelStatus { Layout.fillWidth: true; Layout.topMargin: 1.2 * window.em }
                }
            }
        }
        ColumnLayout {
            id: pane
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 1.6 * window.em
            spacing: 1.2 * window.em
            readonly property bool roomy: width >= 60 * window.em // the exports beside the views
            RowLayout {
                Layout.fillWidth: true
                spacing: 1 * window.em
                Segmented {
                    Layout.fillWidth: !pane.roomy
                    Layout.preferredWidth: pane.roomy ? 30 * window.em : -1
                    em: window.em
                    items: window.views
                    current: Studio.view
                    onPicked: index => Studio.view = index
                }
                Info { visible: pane.roomy; Layout.fillWidth: true; horizontalAlignment: Text.AlignRight }
                ExportStencils { visible: pane.roomy }
                ExportSvg { visible: pane.roomy }
            }
            Preview { Layout.fillWidth: true; Layout.fillHeight: true; em: window.em }
            RowLayout {
                visible: !pane.roomy
                Layout.fillWidth: true
                spacing: 1 * window.em
                Info { Layout.fillWidth: true }
                ExportStencils {}
                ExportSvg {}
            }
        }
    }

    // ---- Phone: tabs, picture, settings, exports ----
    ColumnLayout {
        anchors.fill: parent
        visible: !window.wide
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 4 * window.em
            color: "#16151b"
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 1 * window.em
                anchors.rightMargin: 1 * window.em
                spacing: 0.7 * window.em
                Logo { size: 2.2 * window.em }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { text: qsTr("Pop Stencil"); color: "white"; font.pixelSize: 1.15 * window.em; font.weight: Font.Bold }
                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                        text: Studio.hasPicture ? Studio.fileName : qsTr("Photo → pop art → stencil")
                        color: "#9b99a8"
                        font.pixelSize: 0.85 * window.em
                    }
                }
                PopButton { em: window.em; implicitHeight: 2.4 * window.em; text: qsTr("Open…"); onClicked: openDialog.open() }
            }
        }
        SectionTabs {
            Layout.fillWidth: true
            em: window.em
            labels: window.views
            current: Studio.view
            onPicked: index => Studio.view = index
        }
        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: phone.implicitHeight + 2 * window.em
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ColumnLayout {
                id: phone
                x: 1 * window.em
                y: 1 * window.em
                width: scroller.width - 2 * window.em
                spacing: 0.8 * window.em
                Preview {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max((Studio.hasPicture ? 14 : 25) * window.em, Math.min(phone.width * 1.1, window.height * 0.55))
                    em: window.em
                }
                Info { Layout.fillWidth: true; visible: text.length > 0 }
                Controls { Layout.fillWidth: true; em: window.em }
                ModelStatus { Layout.fillWidth: true; Layout.topMargin: 0.8 * window.em }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 4.4 * window.em
            color: "#16151b"
            Rectangle { width: parent.width; height: 1; color: "#24232a" }
            RowLayout {
                anchors.fill: parent
                anchors.margins: 0.8 * window.em
                spacing: 0.8 * window.em
                ExportStencils { Layout.fillWidth: true; Layout.preferredWidth: 1 }
                ExportSvg { Layout.fillWidth: true; Layout.preferredWidth: 1 }
            }
        }
    }

    Rectangle {
        id: toast
        property alias text: toastText.text
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6 * window.em
        width: Math.min(toastText.implicitWidth + 2.4 * window.em, parent.width - 2 * window.em)
        height: toastText.implicitHeight + 1.4 * window.em
        radius: 0.6 * window.em
        color: "#2c2b33"
        opacity: 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - 2.4 * window.em; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; color: "white" }
        Timer { id: toastTimer; interval: 3500; onTriggered: toast.opacity = 0 }
    }
}
