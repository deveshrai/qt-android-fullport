// The tiles, in a grid whose columns follow the width (one column on a phone).
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import IotDashboard

Flickable {
    id: page
    required property real em
    signal edit(int index, var tile)
    contentHeight: col.implicitHeight + 2 * em
    clip: true
    ScrollBar.vertical: ScrollBar {}
    readonly property int columns: Math.max(1, Math.floor((width - em) / (16 * em)))

    ColumnLayout {
        id: col
        x: page.em; y: page.em
        width: page.width - 2 * page.em
        spacing: page.em
        RowLayout {
            Layout.fillWidth: true
            Text { text: qsTr("Dashboard"); color: "white"; font.pixelSize: page.em * 1.5; font.bold: true; Layout.fillWidth: true }
            Button { text: qsTr("Add a tile"); onClicked: page.edit(-1, { kind: "value", title: "", topic: "", command: "", field: "", unit: "", low: 0, high: 100, color: "#38bdf8", above: NaN, below: NaN }) }
        }
        GridLayout {
            Layout.fillWidth: true
            columns: page.columns
            columnSpacing: page.em
            rowSpacing: page.em
            Repeater {
                model: Hub.tiles
                TileView {
                    required property var modelData
                    data_: modelData
                    em: page.em
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    onEdit: page.edit(index, modelData)
                }
            }
        }
        Text { visible: Hub.tiles.length === 0; text: qsTr("No tiles yet. Add one, or make one from a topic in the Explorer."); color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
    }
}
