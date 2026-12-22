// The activity: the map with the track coloured by speed, heart rate or height; the
// profile; and the numbers, splits and heart-rate zones.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import TrackExplorer

Item {
    id: page
    required property real em
    property int cursor: -1
    signal cursorMoved(int index)
    property string colourBy: "speed"
    readonly property var s: Library.summary
    readonly property bool side: width >= 62 * em
    property int deletePresses: 0

    Text { anchors.centerIn: parent; visible: !page.s.name; text: qsTr("Pick an activity, or import one."); color: "#64748b" }

    FileDialog { id: exportDialog; fileMode: FileDialog.SaveFile; defaultSuffix: "gpx"; nameFilters: [qsTr("GPX (*.gpx)")]
                 currentFile: "file:///" + (page.s.name || "activity").replace(/[^A-Za-z0-9]+/g, "-") + ".gpx"
                 onAccepted: Library.exportGpx(Library.current, selectedFile) }

    GridLayout {
        visible: !!page.s.name
        anchors.fill: parent
        anchors.margins: page.em
        columns: page.side ? 2 : 1
        columnSpacing: page.em
        rowSpacing: 0.6 * page.em

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 3
            spacing: 0.5 * page.em
            RowLayout {
                Layout.fillWidth: true
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { text: page.s.name || ""; font.pixelSize: page.em * 1.3; font.bold: true; color: "#0f172a"; elide: Text.ElideRight; Layout.fillWidth: true }
                    Text { text: (page.s.sport || "") + " · " + (page.s.when || ""); color: "#64748b"; elide: Text.ElideRight; Layout.fillWidth: true }
                }
                ComboBox {
                    id: colour
                    model: [qsTr("Speed"), qsTr("Heart rate"), qsTr("Height"), qsTr("Plain")]
                    onActivated: i => page.colourBy = ["speed", "hr", "ele", "plain"][i]
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 14 * page.em
                radius: 0.6 * page.em
                clip: true
                color: "#e5e7eb"
                MapView {
                    id: map
                    anchors.fill: parent
                    track: Library.current >= 0 ? Library.mapTrack(page.colourBy) : []
                    coloured: page.colourBy !== "plain"
                    cursor: page.cursor
                }
                Column {
                    anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 0.5 * page.em
                    spacing: 0.3 * page.em
                    Button { text: "+"; width: 2.4 * page.em; onClicked: map.zoomBy(1) }
                    Button { text: "−"; width: 2.4 * page.em; onClicked: map.zoomBy(-1) }
                    Button { text: "⤢"; width: 2.4 * page.em; onClicked: map.fit() }
                }
                Text { anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 3; text: Library.tiles ? "© OpenStreetMap contributors" : qsTr("Map tiles off"); color: "#475569"; font.pixelSize: page.em * 0.6 }
            }
            Profile { Layout.fillWidth: true; Layout.preferredHeight: 7 * page.em; em: page.em; cursor: page.cursor; onMoved: i => page.cursorMoved(i) }
        }

        // The numbers.
        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: page.side
            Layout.preferredHeight: page.side ? -1 : 14 * page.em
            Layout.preferredWidth: 2
            contentHeight: numbers.implicitHeight
            clip: true
            ScrollBar.vertical: ScrollBar {}
            ColumnLayout {
                id: numbers
                width: parent.width
                spacing: 0.5 * page.em
                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    columnSpacing: 0.4 * page.em
                    rowSpacing: 0.4 * page.em
                    Repeater {
                        model: [[qsTr("Distance"), page.s.distance], [qsTr("Moving time"), page.s.moving], [page.s.paceLabel, page.s.pace],
                                [qsTr("Climb"), page.s.climb], [qsTr("Highest"), page.s.highest], [qsTr("Elapsed"), page.s.elapsed],
                                [qsTr("Heart rate"), page.s.avgHr], [qsTr("Max heart rate"), page.s.maxHr], [qsTr("Power"), page.s.power]]
                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: tileCol.implicitHeight + 0.8 * page.em
                            radius: 0.5 * page.em
                            color: "white"
                            border.color: "#e2e8f0"
                            ColumnLayout {
                                id: tileCol
                                anchors.fill: parent
                                anchors.margins: 0.4 * page.em
                                spacing: 0
                                Text { text: modelData[0] || ""; color: "#64748b"; font.pixelSize: page.em * 0.7; elide: Text.ElideRight; Layout.fillWidth: true }
                                Text { text: modelData[1] || "–"; color: "#0f172a"; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                            }
                        }
                    }
                }
                Text { text: Library.miles ? qsTr("Splits per mile") : qsTr("Splits per kilometre"); font.bold: true; color: "#0f172a" }
                Repeater {
                    model: Library.splits
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text { text: modelData.n; color: "#64748b"; Layout.preferredWidth: 2.5 * page.em }
                        Text { text: modelData.pace; color: "#0f172a"; Layout.fillWidth: true }
                        Text { text: modelData.climb; color: "#64748b"; Layout.preferredWidth: 4.5 * page.em; horizontalAlignment: Text.AlignRight }
                        Text { text: modelData.hr; color: "#be123c"; Layout.preferredWidth: 2.5 * page.em; horizontalAlignment: Text.AlignRight }
                    }
                }
                Text { visible: page.s.hasHr === true; text: qsTr("Heart-rate zones (max %1)").arg(Library.maxHr); font.bold: true; color: "#0f172a" }
                Repeater {
                    model: page.s.hasHr ? Library.zones : []
                    RowLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        Text { text: modelData.name; color: "#0f172a"; Layout.preferredWidth: 5.5 * page.em }
                        Rectangle {
                            Layout.fillWidth: true; height: 0.7 * page.em; radius: 3; color: "#f1f5f9"
                            Rectangle { width: parent.width * modelData.fraction; height: parent.height; radius: 3; color: ["#94a3b8", "#22c55e", "#eab308", "#f97316", "#dc2626"][index] }
                        }
                        Text { text: modelData.time; color: "#64748b"; Layout.preferredWidth: 4 * page.em; horizontalAlignment: Text.AlignRight }
                    }
                }
                Flow {
                    Layout.fillWidth: true
                    Layout.topMargin: 0.5 * page.em
                    spacing: 0.4 * page.em
                    Button { text: qsTr("Export GPX…"); onClicked: exportDialog.open() }
                    Button {
                        text: page.deletePresses ? qsTr("Press again to delete") : qsTr("Delete")
                        onClicked: { if (++page.deletePresses >= 2) { page.deletePresses = 0; Library.remove(Library.current) } }
                    }
                }
            }
        }
    }
    Connections { target: Library; function onCurrentChanged() { page.deletePresses = 0 } }
}
