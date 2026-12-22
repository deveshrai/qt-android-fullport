// A drink on the menu: its cup as it would come with the current options, name, note, price.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: tile
    required property var drink
    required property var options
    required property real em
    property bool selected: false
    signal picked()

    implicitWidth: 8 * em
    implicitHeight: 9.5 * em
    radius: 0.8 * em
    color: selected ? "#fff7ed" : hover.hovered ? "#fbf7f2" : "white"
    border.color: selected ? "#c2410c" : "#e7e1da"
    border.width: selected ? 2 : 1
    Behavior on color { ColorAnimation { duration: 150 } }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0.5 * tile.em
        spacing: 0
        Cup {
            Layout.fillWidth: true
            Layout.fillHeight: true
            saucer: false
            layers: Coffee.layersAt(Coffee.recipe(tile.drink, tile.options), 1, tile.options)
        }
        Text { text: tile.drink.name; font.bold: true; color: "#3b2a20"; Layout.alignment: Qt.AlignHCenter }
        Text { text: tile.drink.note; color: "#8a7b6f"; font.pixelSize: tile.em * 0.62; elide: Text.ElideRight; Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter }
        Text { text: Coffee.money(Coffee.price(tile.drink, tile.options)); color: "#c2410c"; font.bold: true; Layout.alignment: Qt.AlignHCenter }
    }
    HoverHandler { id: hover }
    TapHandler { onTapped: tile.picked() }
}
