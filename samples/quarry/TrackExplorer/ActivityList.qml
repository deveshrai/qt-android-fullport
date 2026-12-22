// Every activity, newest first, with its distance, time and climb, and the last 30 days
// added up. Import GPX and FIT files.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import TrackExplorer

Rectangle {
    id: list
    required property real em
    signal opened
    signal showSettings
    property bool showSettingsButton: true // the phone has a Settings tab
    color: "white"
    property string note: ""
    readonly property var icons: ({ "Run": "🏃", "Ride": "🚴", "Hike": "🥾", "Walk": "🚶", "Activity": "📍" })

    FileDialog {
        id: importDialog
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Activities (*.gpx *.fit *.GPX *.FIT)"), qsTr("All files (*)")]
        onAccepted: list.note = Library.importFiles(selectedFiles)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: list.em
        spacing: 0.6 * list.em
        RowLayout {
            Layout.fillWidth: true
            Text { text: qsTr("Activities"); font.pixelSize: list.em * 1.4; font.bold: true; color: "#0f172a"; Layout.fillWidth: true }
            Button { text: qsTr("Import…"); onClicked: importDialog.open() }
        }
        Text { visible: list.note !== ""; text: list.note; color: "#475569"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: month.implicitHeight + list.em
            radius: 0.6 * list.em
            color: "#fff7ed"
            ColumnLayout {
                id: month
                anchors.fill: parent
                anchors.margins: 0.5 * list.em
                spacing: 0
                Text { text: qsTr("LAST 30 DAYS"); color: "#9a3412"; font.bold: true; font.pixelSize: list.em * 0.65 }
                Text { color: "#0f172a"; wrapMode: Text.Wrap; Layout.fillWidth: true
                       text: qsTr("%n activity(s) · %1 · %2 · %3 up", "", Library.lastMonth.count).arg(Library.lastMonth.distance).arg(Library.lastMonth.time).arg(Library.lastMonth.climb) }
            }
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 0.2 * list.em
            model: Library.activities
            ScrollBar.vertical: ScrollBar {}
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: ListView.view.width
                height: 3.6 * list.em
                radius: 0.5 * list.em
                color: Library.current === index ? "#ffedd5" : hover.hovered ? "#f8fafc" : "transparent"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 0.5 * list.em
                    Text { text: list.icons[modelData.sport] || "📍"; font.pixelSize: list.em * 1.4 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text { text: modelData.name; color: "#0f172a"; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { color: "#64748b"; font.pixelSize: list.em * 0.75; elide: Text.ElideRight; Layout.fillWidth: true
                               text: Qt.formatDate(new Date(modelData.start * 1000), "d MMM yyyy") + " · " + Library.formatDistance(modelData.distance)
                                     + " · ↑" + Math.round(modelData.climb) + " m" }
                    }
                }
                HoverHandler { id: hover }
                TapHandler { onTapped: { Library.open(index); list.opened() } }
            }
        }
        Button { visible: list.showSettingsButton; text: "⚙️ " + qsTr("Settings"); flat: true; onClicked: list.showSettings() }
    }
}
