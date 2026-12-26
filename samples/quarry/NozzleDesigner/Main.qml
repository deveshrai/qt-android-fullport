// The window. Wide: the inputs on the left, the views, and the results on the right; a
// little narrower, the results move under the inputs. On a phone: the view on top, and the
// inputs, results and exports as tabs below it.
import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import NozzleDesigner

ApplicationWindow {
    id: window
    width: 1400
    height: 880
    visible: true
    title: qsTr("Nozzle Designer")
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
    readonly property bool wide: width >= 44 * em
    readonly property bool roomy: width >= 70 * em
    property int view: 0
    property int tab: 0
    property string saveKind: "stl"
    property var startView

    function showToast(text) { toast.text = text; toast.opacity = 1; toastTimer.restart() }
    Connections { target: Designer; function onToast(text) { window.showToast(text) } }

    FileDialog {
        id: saveDialog
        fileMode: FileDialog.SaveFile
        readonly property var names: ({ stl: "STL", step: "STEP", csv: "CSV" })
        title: qsTr("Export %1").arg(names[window.saveKind])
        defaultSuffix: window.saveKind
        nameFilters: [names[window.saveKind] + " (*." + window.saveKind + ")"]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        selectedFile: currentFolder + "/" + Designer.suggestedName(window.saveKind)
        onAccepted: Designer.save(window.saveKind, selectedFile)
    }
    function saveAs(kind) { saveKind = kind; saveDialog.open() }

    // ---- The inputs ----
    component PropellantCard: Section {
        title: qsTr("Propellant")
        ComboBox { Layout.fillWidth: true; model: Designer.propellants; currentIndex: Designer.propellant; onActivated: i => Designer.propellant = i }
        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; text: Designer.propellantInfo; color: Theme.muted; font.pixelSize: 0.8 * Theme.em }
    }
    component ChamberCard: Section {
        title: qsTr("Chamber")
        NumberSlider { Layout.fillWidth: true; label: qsTr("Chamber pressure"); unit: qsTr("bar"); from: 5; to: 300; stepSize: 1; value: Designer.pc; onMoved: v => Designer.pc = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Contraction ratio"); unit: "Ac/At"; from: 1.5; to: 10; stepSize: 0.1; value: Designer.contraction; onMoved: v => Designer.contraction = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Characteristic length L*"); unit: "m"; from: 0.3; to: 3; stepSize: 0.05; decimals: 2; value: Designer.lstar; onMoved: v => Designer.lstar = v }
    }
    component SizeCard: Section {
        title: qsTr("Size")
        Segments { Layout.fillWidth: true; items: [qsTr("Set the thrust"), qsTr("Set the throat")]; current: Designer.sizeMode; onPicked: i => Designer.sizeMode = i }
        NumberSlider { Layout.fillWidth: true; visible: Designer.sizeMode === 0; label: qsTr("Thrust at the design altitude"); unit: qsTr("kN"); from: 0.5; to: 2500; stepSize: 0.5; decimals: 1; value: Designer.thrust; onMoved: v => Designer.thrust = v }
        NumberSlider { Layout.fillWidth: true; visible: Designer.sizeMode === 1; label: qsTr("Throat diameter"); unit: qsTr("mm"); from: 5; to: 800; stepSize: 1; value: Designer.throat; onMoved: v => Designer.throat = v }
    }
    component ExpansionCard: Section {
        title: qsTr("Expansion")
        NumberSlider { Layout.fillWidth: true; label: qsTr("Design altitude"); unit: qsTr("km"); from: 0; to: 80; stepSize: 0.5; value: Designer.altitude; onMoved: v => Designer.altitude = v }
        Segments { Layout.fillWidth: true; items: [qsTr("Best for the altitude"), qsTr("Set the ratio")]; current: Designer.expMode; onPicked: i => Designer.expMode = i }
        NumberSlider { Layout.fillWidth: true; visible: Designer.expMode === 1; label: qsTr("Expansion ratio"); from: 1.5; to: 300; stepSize: 0.5; value: Designer.eps; onMoved: v => Designer.eps = v }
    }
    component ContourCard: Section {
        title: qsTr("Contour")
        Segments { Layout.fillWidth: true; items: [qsTr("Bell (Rao, 80%)"), qsTr("Cone (15°)")]; current: Designer.contour; onPicked: i => Designer.contour = i }
    }
    component StructureCard: Section {
        title: qsTr("Structure")
        ComboBox { Layout.fillWidth: true; model: Designer.materials; currentIndex: Designer.material; onActivated: i => Designer.material = i }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Safety factor"); from: 1.2; to: 4; stepSize: 0.1; value: Designer.safety; onMoved: v => Designer.safety = v }
    }
    component ClusterCard: Section {
        title: qsTr("Cluster")
        NumberSlider { Layout.fillWidth: true; label: qsTr("Engines"); from: 1; to: 9; stepSize: 1; value: Designer.cluster; onMoved: v => Designer.cluster = v }
        NumberSlider { Layout.fillWidth: true; label: qsTr("Gap between nozzles"); unit: qsTr("mm"); from: 0; to: 300; stepSize: 1; value: Designer.spacing; onMoved: v => Designer.spacing = v }
    }
    component ExportButtons: GridLayout {
        columns: width > 34 * Theme.em ? 4 : 2
        columnSpacing: 0.5 * Theme.em
        rowSpacing: 0.5 * Theme.em
        Button2 { Layout.fillWidth: true; primary: true; text: qsTr("Export STL"); onClicked: window.saveAs("stl") }
        Button2 { Layout.fillWidth: true; text: qsTr("Export STEP"); onClicked: window.saveAs("step") }
        Button2 { Layout.fillWidth: true; text: qsTr("Contour (CSV)"); onClicked: window.saveAs("csv") }
        Button2 { Layout.fillWidth: true; text: qsTr("Reset the 3D view"); onClicked: { window.view = 1; Designer.resetView() } }
    }
    component Warning: Rectangle {
        visible: Designer.warning.length > 0
        implicitHeight: warnText.implicitHeight + 1.4 * Theme.em
        radius: 0.6 * Theme.em
        color: "#2a2210"
        border.color: "#5c4a14"
        Text { id: warnText; x: 0.7 * Theme.em; y: 0.7 * Theme.em; width: parent.width - 1.4 * Theme.em; wrapMode: Text.Wrap; text: Designer.warning; color: Theme.warn }
    }
    component PerformanceCard: Readouts { title: qsTr("Performance"); rows: Designer.performance }
    component GeometryCard: Readouts { title: qsTr("Geometry"); rows: Designer.geometry }
    component StructureReadouts: Readouts { title: qsTr("Structure and mass"); rows: Designer.structure }
    component Brand: RowLayout {
        spacing: 0.7 * Theme.em
        Image { source: "icons/app-icon.svg"; sourceSize: Qt.size(2.4 * Theme.em * Screen.devicePixelRatio, 2.4 * Theme.em * Screen.devicePixelRatio)
                Layout.preferredWidth: 2.4 * Theme.em; Layout.preferredHeight: 2.4 * Theme.em }
        ColumnLayout {
            spacing: 0
            Text { text: qsTr("Nozzle Designer"); color: Theme.ink; font.weight: Font.Bold; font.pixelSize: 1.1 * Theme.em }
            Text { text: qsTr("ideal-rocket isentropic flow"); color: Theme.muted; font.pixelSize: 0.8 * Theme.em }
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
        // Clear of a phone's status bar, camera and gesture bar.
        anchors.topMargin: parent.SafeArea.margins.top
        anchors.bottomMargin: parent.SafeArea.margins.bottom
        anchors.leftMargin: parent.SafeArea.margins.left
        anchors.rightMargin: parent.SafeArea.margins.right
        visible: window.wide
        spacing: 0
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 21 * window.em
            color: Theme.panel
            Scroller {
                anchors.fill: parent
                Brand {}
                PropellantCard { Layout.fillWidth: true }
                ChamberCard { Layout.fillWidth: true }
                SizeCard { Layout.fillWidth: true }
                ExpansionCard { Layout.fillWidth: true }
                ContourCard { Layout.fillWidth: true }
                StructureCard { Layout.fillWidth: true }
                ClusterCard { Layout.fillWidth: true }
                Warning { Layout.fillWidth: true; visible: !window.roomy && Designer.warning.length > 0 }
                PerformanceCard { Layout.fillWidth: true; visible: !window.roomy }
                GeometryCard { Layout.fillWidth: true; visible: !window.roomy }
                StructureReadouts { Layout.fillWidth: true; visible: !window.roomy }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 1.2 * window.em
            spacing: 0.8 * window.em
            RowLayout {
                Layout.fillWidth: true
                Text { id: nozzleTitle; Layout.fillWidth: true; Layout.minimumWidth: implicitWidth; text: qsTr("Nozzle"); color: Theme.ink; font.pixelSize: 1.5 * window.em; font.weight: Font.Bold }
                SectionTabs {
                    Layout.preferredWidth: Math.min(18 * window.em, parent.width - nozzleTitle.implicitWidth - window.em)
                    em: window.em
                    labels: [qsTr("Profile"), qsTr("3D"), qsTr("Flow")]
                    current: window.view
                    onPicked: i => window.view = i
                }
            }
            Text { Layout.fillWidth: true; Layout.topMargin: -0.4 * window.em; wrapMode: Text.Wrap; text: Designer.summary; color: Theme.muted }
            ViewArea { id: wideView; view: window.view; Layout.fillWidth: true; Layout.fillHeight: true }
            ExportButtons { Layout.fillWidth: true }
        }
        Rectangle {
            visible: window.roomy
            Layout.fillHeight: true
            Layout.preferredWidth: 20 * window.em
            color: Theme.panel
            Scroller {
                anchors.fill: parent
                PerformanceCard { Layout.fillWidth: true }
                GeometryCard { Layout.fillWidth: true }
                StructureReadouts { Layout.fillWidth: true }
                Warning { Layout.fillWidth: true }
            }
        }
    }

    // ---- Phone ----
    ColumnLayout {
        anchors.fill: parent
        // Clear of a phone's status bar, camera and gesture bar.
        anchors.topMargin: parent.SafeArea.margins.top
        anchors.bottomMargin: parent.SafeArea.margins.bottom
        anchors.leftMargin: parent.SafeArea.margins.left
        anchors.rightMargin: parent.SafeArea.margins.right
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
                    Text { text: qsTr("Nozzle Designer"); color: Theme.ink; font.weight: Font.Bold }
                    Text { Layout.fillWidth: true; elide: Text.ElideRight; text: Designer.summary; color: Theme.muted; font.pixelSize: 0.8 * window.em }
                }
            }
        }
        Segments {
            Layout.fillWidth: true
            Layout.margins: 0.6 * window.em
            Layout.bottomMargin: 0
            items: [qsTr("Profile"), qsTr("3D"), qsTr("Flow")]
            current: window.view
            onPicked: i => window.view = i
        }
        ViewArea { id: phoneView; compact: true; view: window.view; Layout.fillWidth: true; Layout.preferredHeight: Math.max(13 * window.em, window.height * 0.38) }
        SectionTabs {
            Layout.fillWidth: true
            em: window.em
            labels: [qsTr("Design"), qsTr("Results"), qsTr("Export")]
            current: window.tab
            onPicked: i => window.tab = i
        }
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.tab
            Scroller {
                PropellantCard { Layout.fillWidth: true } ChamberCard { Layout.fillWidth: true } SizeCard { Layout.fillWidth: true }
                ExpansionCard { Layout.fillWidth: true } ContourCard { Layout.fillWidth: true } StructureCard { Layout.fillWidth: true }
                ClusterCard { Layout.fillWidth: true }
            }
            Scroller {
                Warning { Layout.fillWidth: true } PerformanceCard { Layout.fillWidth: true } GeometryCard { Layout.fillWidth: true }
                StructureReadouts { Layout.fillWidth: true }
            }
            Scroller {
                ExportButtons { Layout.fillWidth: true }
                Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.muted; font.pixelSize: 0.85 * window.em
                       text: qsTr("STL (binary, watertight) and STEP (AP214, true curved surfaces) are in millimetres; a cluster exports as one file. The CSV has the contour with Mach, p/pc and T/Tc along it.") }
            }
        }
    }
    // One 3D view at a time gets the model: the one that's showing.
    onWideChanged: Designer.view = wide ? wideView.scene : phoneView.scene
    Component.onCompleted: {
        Designer.view = wide ? wideView.scene : phoneView.scene
        Designer.resetView()
        if (startView !== undefined) view = startView
    }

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
