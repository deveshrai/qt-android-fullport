// One watchlist row: symbol, name, price and the day's change, highlighted when selected.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: row
    property string symbol
    property string name
    property var quote: null
    property bool selected
    required property real em
    signal clicked
    implicitHeight: 3 * em
    radius: 0.5 * em
    color: selected ? "#1e2635" : hover.hovered ? "#181e2b" : "transparent"
    readonly property bool up: !quote || quote.change >= 0
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 0.6 * row.em
        anchors.rightMargin: 0.6 * row.em
        ColumnLayout {
            spacing: 0
            Layout.fillWidth: true
            Text { text: row.symbol; color: "#f1f5f9"; font.bold: true }
            Text { text: row.name; color: "#64748b"; font.pixelSize: row.em * 0.7; elide: Text.ElideRight; Layout.fillWidth: true }
        }
        ColumnLayout {
            spacing: 0
            Text { Layout.alignment: Qt.AlignRight; text: row.quote ? row.quote.price.toFixed(2) : "–"; color: "#e2e8f0" }
            Text { Layout.alignment: Qt.AlignRight; text: row.quote ? (row.up ? "+" : "−") + Math.abs(row.quote.changePercent).toFixed(2) + "%" : ""
                   color: row.up ? "#22c55e" : "#ef4444"; font.pixelSize: row.em * 0.75 }
        }
    }
    HoverHandler { id: hover }
    TapHandler { onTapped: row.clicked() }
}
