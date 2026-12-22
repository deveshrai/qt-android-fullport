// The window. Wide: the steps (source, clean, mesh, export) on the left, the 3D view, and
// the readouts on the right; a little narrower, the readouts move under the steps. On a
// phone: the view on top, and the steps as tabs below it.
import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PointCloud

ApplicationWindow {
    id: window
    width: 1400
    height: 880
    visible: true
    title: qsTr("Point Cloud Studio")
    color: Theme.bg
    palette.window: Theme.bg
    palette.windowText: Theme.ink
    palette.base: Theme.card
    palette.alternateBase: Theme.panel
    palette.text: Theme.ink
    palette.button: "#172235"
    palette.buttonText: Theme.ink
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentInk
    palette.placeholderText: Theme.faint
    palette.mid: Theme.line
    palette.midlight: "#24324a"
    palette.dark: Theme.accent
    palette.light: "#1c2a40"
    palette.shadow: "black"
    palette.brightText: "white"
    palette.toolTipBase: Theme.card
    palette.toolTipText: Theme.ink
    palette.link: Theme.accent

    FontMetrics { id: fm }
    readonly property real em: fm.height
    Binding { target: Theme; property: "em"; value: window.em }
    readonly property bool wide: width >= 44 * em        // the steps beside the view
    readonly property bool roomy: width >= 70 * em       // and the readouts on the right
    property int tab: 0                                  // on a phone
    property int saveKind: 0

    function showToast(text) { toast.text = text; toast.opacity = 1; toastTimer.restart() }
    Connections { target: Scan; function onToast(text) { window.showToast(text) } }

    FileDialog {
        id: openDialog
        title: qsTr("Open a point cloud")
        nameFilters: [qsTr("Point clouds (*.ply *.xyz *.txt *.csv *.pts *.asc *.pcd *.las *.obj)"), qsTr("All files (*)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: Scan.openFile(selectedFile)
    }
    FileDialog {
        id: saveDialog
        fileMode: FileDialog.SaveFile
        readonly property var kinds: [["STL", "stl"], ["OBJ", "obj"], ["PLY", "ply"], ["PLY", "ply"]]
        title: qsTr("Save as %1").arg(kinds[window.saveKind][0])
        defaultSuffix: kinds[window.saveKind][1]
        nameFilters: [kinds[window.saveKind][0] + " (*." + kinds[window.saveKind][1] + ")"]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        selectedFile: currentFolder + "/" + Scan.suggestedName(window.saveKind)
        onAccepted: Scan.save(window.saveKind, selectedFile)
    }
    function saveAs(kind) { saveKind = kind; saveDialog.open() }

    // ---- The steps ----
    component SourceCard: Section {
        title: qsTr("Source")
        Button2 { Layout.fillWidth: true; primary: true; text: qsTr("Open a point cloud…"); enabled: !Scan.busy; onClicked: openDialog.open() }
        Text { text: qsTr("PLY, XYZ / CSV / PTS, PCD, LAS, OBJ"); color: Theme.faint; font.pixelSize: 0.75 * Theme.em }
        Text { text: qsTr("Or a sample"); color: Theme.muted }
        ComboBox {
            Layout.fillWidth: true
            model: Scan.sampleNames
            currentIndex: Scan.sample
            displayText: currentIndex < 0 ? qsTr("Pick one…") : currentText
            enabled: !Scan.busy
            onActivated: index => Scan.loadSample(index)
        }
        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; visible: text.length > 0; text: Scan.sourceInfo; color: Theme.muted; font.pixelSize: 0.85 * Theme.em }
    }
    component CleanCard: Section {
        title: qsTr("Clean")
        NumberSlider { Layout.fillWidth: true; label: qsTr("Thin: one point per (× spacing)"); from: 0; to: 8; stepSize: 0.5; value: Scan.voxel; onMoved: v => Scan.voxel = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Outliers: neighbours"); from: 4; to: 64; stepSize: 1; value: Scan.outlierK; onMoved: v => Scan.outlierK = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Outliers: beyond"); unit: "σ"; from: 0.5; to: 5; stepSize: 0.1; value: Scan.outlierSd; onMoved: v => Scan.outlierSd = v }
        RowLayout {
            Layout.fillWidth: true
            spacing: 0.6 * Theme.em
            Button2 { Layout.fillWidth: true; Layout.preferredWidth: 1; text: qsTr("Clean"); enabled: Scan.hasCloud && !Scan.busy; onClicked: Scan.clean() }
            Button2 { Layout.fillWidth: true; Layout.preferredWidth: 1; text: qsTr("Undo cleaning"); enabled: Scan.cleaned && !Scan.busy; onClicked: Scan.resetCloud() }
        }
    }
    component MeshCard: Section {
        title: qsTr("Mesh")
        Segments { Layout.fillWidth: true; items: [qsTr("Closed surface"), qsTr("Terrain")]; current: Scan.method; onPicked: i => Scan.method = i }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.faint
            font.pixelSize: 0.8 * Theme.em
            text: Scan.method === 0 ? qsTr("A watertight skin from the points' normals (signed distance).")
                                    : qsTr("A sheet over the ground, from the heights on a grid.")
        }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Detail"); unit: qsTr("cells"); from: 32; to: 320; stepSize: 8; value: Scan.resolution; onMoved: v => Scan.resolution = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Smoothing"); unit: qsTr("passes"); from: 0; to: 30; stepSize: 1; value: Scan.smoothing; onMoved: v => Scan.smoothing = v }
        Button2 { Layout.fillWidth: true; primary: true; text: qsTr("Build the mesh"); enabled: Scan.hasCloud && !Scan.busy; onClicked: Scan.buildMesh() }
    }
    component ExportCard: Section {
        title: qsTr("Export")
        RowLayout {
            Layout.fillWidth: true
            spacing: 0.5 * Theme.em
            Repeater {
                model: ["STL", "OBJ", "PLY"]
                Button2 { required property int index; required property string modelData
                          Layout.fillWidth: true; Layout.preferredWidth: 1; text: modelData; enabled: Scan.hasMesh; onClicked: window.saveAs(index) }
            }
        }
        Button2 { Layout.fillWidth: true; text: qsTr("The cleaned points (PLY)"); enabled: Scan.hasCloud; onClicked: window.saveAs(3) }
        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; visible: !Scan.hasMesh; text: qsTr("No mesh yet: clean the points if they need it, then build one."); color: Theme.faint; font.pixelSize: 0.8 * Theme.em }
    }
    component LookCard: Section {
        title: qsTr("Show")
        Segments { Layout.fillWidth: true; items: [qsTr("Points"), qsTr("Mesh"), qsTr("Both")]; current: Scan.show; onPicked: i => Scan.show = i; enabled: Scan.hasMesh; opacity: enabled ? 1 : 0.5 }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Point size (× spacing)"); from: 0.2; to: 4; stepSize: 0.1; value: Scan.pointScale; onMoved: v => Scan.pointScale = v }
        Text { text: qsTr("Colour the points by"); color: Theme.muted }
        Segments { Layout.fillWidth: true; items: [qsTr("Theirs"), qsTr("Height"), qsTr("Normal"), qsTr("One")]; current: Scan.colorMode; onPicked: i => Scan.colorMode = i }
    }
    component Warning: Rectangle {
        visible: Scan.warning.length > 0
        implicitHeight: warnText.implicitHeight + 1.4 * Theme.em
        radius: 0.6 * Theme.em
        color: "#2a2210"
        border.color: "#5c4a14"
        Text { id: warnText; x: 0.7 * Theme.em; y: 0.7 * Theme.em; width: parent.width - 1.4 * Theme.em; wrapMode: Text.Wrap; text: Scan.warning; color: Theme.warn }
    }
    component CloudCard: Readouts { title: qsTr("Point cloud"); rows: Scan.cloudStats; empty: qsTr("Nothing loaded yet.") }
    component MeshStatsCard: Readouts { title: qsTr("Mesh"); rows: Scan.meshStats; empty: qsTr("No mesh yet.") }
    component GettingAbout: Section {
        title: qsTr("Getting about")
        Repeater {
            model: [qsTr("Drag to turn it"), qsTr("Right-drag, Shift-drag or two fingers to slide"), qsTr("Scroll or pinch to zoom"), qsTr("Double-click (or Fit) to see it all")]
            Text { required property string modelData; Layout.fillWidth: true; wrapMode: Text.Wrap; text: modelData; color: Theme.muted; font.pixelSize: 0.85 * Theme.em }
        }
    }
    component Brand: RowLayout {
        spacing: 0.7 * Theme.em
        Image { source: "icons/app-icon.svg"; sourceSize: Qt.size(2.4 * Theme.em * Screen.devicePixelRatio, 2.4 * Theme.em * Screen.devicePixelRatio)
                Layout.preferredWidth: 2.4 * Theme.em; Layout.preferredHeight: 2.4 * Theme.em }
        ColumnLayout {
            spacing: 0
            Text { text: qsTr("Point Cloud Studio"); color: Theme.ink; font.weight: Font.Bold; font.pixelSize: 1.1 * Theme.em }
            Text { text: qsTr("scans to meshes"); color: Theme.muted; font.pixelSize: 0.8 * Theme.em }
        }
    }
    component Scroller: Flickable {
        default property alias content: col.data
        contentHeight: col.implicitHeight + 2 * Theme.em
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ColumnLayout { id: col; x: Theme.em; y: Theme.em; width: parent.width - 2 * Theme.em; spacing: 0.9 * Theme.em }
    }

    // ---- Wide ----
    RowLayout {
        anchors.fill: parent
        visible: window.wide
        spacing: 0
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 21 * window.em
            color: Theme.panel
            Scroller {
                anchors.fill: parent
                Brand {}
                SourceCard { Layout.fillWidth: true }
                CleanCard { Layout.fillWidth: true }
                MeshCard { Layout.fillWidth: true }
                ExportCard { Layout.fillWidth: true }
                Warning { Layout.fillWidth: true; visible: !window.roomy && Scan.warning.length > 0 }
                CloudCard { Layout.fillWidth: true; visible: !window.roomy }
                MeshStatsCard { Layout.fillWidth: true; visible: !window.roomy }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 1.2 * window.em
            spacing: 0.8 * window.em
            RowLayout {
                Layout.fillWidth: true
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: Scan.sourceName || qsTr("No scan yet"); color: Theme.ink; font.pixelSize: 1.5 * window.em; font.weight: Font.Bold }
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: Scan.summary; color: Theme.muted }
                }
                Segments { items: [qsTr("Points"), qsTr("Mesh"), qsTr("Both")]; current: Scan.show; onPicked: i => Scan.show = i; enabled: Scan.hasMesh; opacity: enabled ? 1 : 0.5 }
            }
            ViewArea { id: wideView; Layout.fillWidth: true; Layout.fillHeight: true }
            GridLayout {
                Layout.fillWidth: true
                columns: width > 40 * window.em ? 2 : 1
                columnSpacing: 1.2 * window.em
                NumberSlider { Layout.fillWidth: true; label: qsTr("Point size (× spacing)"); from: 0.2; to: 4; stepSize: 0.1; value: Scan.pointScale; onMoved: v => Scan.pointScale = v }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0.2 * window.em
                    Text { text: qsTr("Colour the points by"); color: Theme.ink }
                    Segments { Layout.fillWidth: true; items: [qsTr("Their colours"), qsTr("Height"), qsTr("Normal"), qsTr("One colour")]; current: Scan.colorMode; onPicked: i => Scan.colorMode = i }
                }
            }
        }
        Rectangle {
            visible: window.roomy
            Layout.fillHeight: true
            Layout.preferredWidth: 19 * window.em
            color: Theme.panel
            Scroller {
                anchors.fill: parent
                CloudCard { Layout.fillWidth: true }
                MeshStatsCard { Layout.fillWidth: true }
                Warning { Layout.fillWidth: true }
                GettingAbout { Layout.fillWidth: true }
            }
        }
    }

    // ---- Phone ----
    ColumnLayout {
        anchors.fill: parent
        visible: !window.wide
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 3.8 * window.em
            color: Theme.panel
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: window.em
                anchors.rightMargin: window.em
                spacing: 0.6 * window.em
                Image { source: "icons/app-icon.svg"; sourceSize: Qt.size(2.2 * window.em * Screen.devicePixelRatio, 2.2 * window.em * Screen.devicePixelRatio)
                        Layout.preferredWidth: 2.2 * window.em; Layout.preferredHeight: 2.2 * window.em }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: Scan.sourceName || qsTr("Point Cloud Studio"); color: Theme.ink; font.weight: Font.Bold }
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: Scan.summary || qsTr("scans to meshes"); color: Theme.muted; font.pixelSize: 0.8 * window.em }
                }
                Button2 { primary: true; text: qsTr("Open…"); implicitHeight: 2.3 * window.em; enabled: !Scan.busy; onClicked: openDialog.open() }
            }
        }
        ViewArea { id: phoneView; compact: true; Layout.fillWidth: true; Layout.preferredHeight: Math.max(14 * window.em, window.height * 0.45) }
        SectionTabs {
            Layout.fillWidth: true
            em: window.em
            labels: [qsTr("Scan"), qsTr("Clean"), qsTr("Mesh"), qsTr("Details")]
            current: window.tab
            onPicked: i => window.tab = i
        }
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.tab
            Scroller { SourceCard { Layout.fillWidth: true } LookCard { Layout.fillWidth: true } }
            Scroller { CleanCard { Layout.fillWidth: true } }
            Scroller { MeshCard { Layout.fillWidth: true } ExportCard { Layout.fillWidth: true } }
            Scroller { Warning { Layout.fillWidth: true } CloudCard { Layout.fillWidth: true } MeshStatsCard { Layout.fillWidth: true } GettingAbout { Layout.fillWidth: true } }
        }
    }
    // One view at a time gets the scene: the one that's showing.
    onWideChanged: Scan.view = wide ? wideView.view : phoneView.view
    Component.onCompleted: Scan.view = wide ? wideView.view : phoneView.view

    Rectangle {
        id: toast
        property alias text: toastText.text
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 2 * window.em
        width: Math.min(toastText.implicitWidth + 2.4 * window.em, parent.width - 2 * window.em)
        height: toastText.implicitHeight + 1.2 * window.em
        radius: 0.6 * window.em
        color: "#1f2b3f"
        opacity: 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text { id: toastText; anchors.centerIn: parent; width: parent.width - 2.4 * window.em; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; color: Theme.ink }
        Timer { id: toastTimer; interval: 3500; onTriggered: toast.opacity = 0 }
    }
}
