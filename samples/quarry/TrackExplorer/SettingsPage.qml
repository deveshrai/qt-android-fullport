// Kilometres or miles, the maximum heart rate (for the zones), map tiles on or off.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TrackExplorer

Item {
    id: page
    required property real em
    ColumnLayout {
        x: page.em; y: page.em
        width: Math.min(page.width - 2 * page.em, 36 * page.em)
        spacing: page.em
        Text { text: qsTr("Settings"); font.pixelSize: page.em * 1.4; font.bold: true; color: "#0f172a" }
        RowLayout {
            Text { text: qsTr("Units"); color: "#0f172a"; Layout.preferredWidth: 10 * page.em }
            RadioButton { text: qsTr("Kilometres"); checked: !Library.miles; onClicked: Library.miles = false }
            RadioButton { text: qsTr("Miles"); checked: Library.miles; onClicked: Library.miles = true }
        }
        RowLayout {
            Text { text: qsTr("Maximum heart rate"); color: "#0f172a"; Layout.preferredWidth: 10 * page.em }
            SpinBox { from: 120; to: 230; value: Library.maxHr; editable: true; onValueModified: Library.maxHr = value }
        }
        RowLayout {
            Text { text: qsTr("Map and elevation tiles"); color: "#0f172a"; Layout.preferredWidth: 10 * page.em }
            Switch { checked: Library.tiles; onToggled: Library.tiles = checked }
        }
        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: "#64748b"
               text: qsTr("Tiles are kept on this device once fetched. With them off, the map is a grid and the 3D ground comes from the track's own heights. Maps © OpenStreetMap contributors; heights: Terrarium elevation tiles (AWS open data).") }
    }
}
