// The food database (per 100 g, typical GI), and barcode lookup with Open Food Facts.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Nutrition

Item {
    id: page
    required property real em
    property var found: null
    property string barcodeNote: ""
    Connections {
        target: Nutrition
        function onBarcodeFound(food) { page.found = food; page.barcodeNote = "" }
        function onBarcodeFailed(m) { page.found = null; page.barcodeNote = m }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.em
        spacing: 0.7 * page.em
        Text { text: qsTr("Foods"); font.pixelSize: page.em * 1.5; font.bold: true; color: "#1f2d27" }
        Card {
            em: page.em
            title: qsTr("Barcode")
            Layout.fillWidth: true
            RowLayout {
                Layout.fillWidth: true
                TextField { id: code; Layout.fillWidth: true; placeholderText: qsTr("The digits under the barcode"); inputMethodHints: Qt.ImhDigitsOnly; onAccepted: Nutrition.lookUpBarcode(text) }
                Button { text: qsTr("Look up"); onClicked: Nutrition.lookUpBarcode(code.text) }
            }
            Text { visible: page.barcodeNote !== ""; text: page.barcodeNote; color: "#b45309"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            Text { text: qsTr("Data: Open Food Facts, under the Open Database License."); color: "#64748b"; font.pixelSize: page.em * 0.8; wrapMode: Text.Wrap; Layout.fillWidth: true }
            RowLayout {
                visible: page.found !== null
                Layout.fillWidth: true
                Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: "#1f2d27"
                       text: page.found ? qsTr("%1: %2 kcal, P %3 g, C %4 g, F %5 g per 100 g").arg(page.found.name).arg(Math.round(page.found.per100.kcal))
                                          .arg(page.found.per100.protein.toFixed(1)).arg(page.found.per100.carbs.toFixed(1)).arg(page.found.per100.fat.toFixed(1)) : "" }
                Button { text: qsTr("Add to foods"); highlighted: true; onClicked: { Nutrition.addFood(page.found); page.barcodeNote = qsTr("Added %1.").arg(page.found.name); page.found = null; code.text = "" } }
            }
        }
        TextField { id: search; Layout.fillWidth: true; placeholderText: qsTr("Search %1 foods…").arg(list.count) }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: Nutrition.revision >= 0 ? Nutrition.foods(search.text) : null
            ScrollBar.vertical: ScrollBar {}
            header: RowLayout {
                width: list.width
                Text { text: qsTr("Per 100 g"); color: "#6b7c73"; Layout.fillWidth: true }
                Repeater { model: [qsTr("kcal"), "P", "C", "F", "GI"]
                           Text { required property string modelData; text: modelData; color: "#6b7c73"; Layout.preferredWidth: 3 * page.em; horizontalAlignment: Text.AlignRight } }
            }
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: list.width
                height: 2.6 * page.em
                color: index % 2 ? "transparent" : "#eef4f0"
                radius: 0.3 * page.em
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 0.4 * page.em; anchors.rightMargin: 0.4 * page.em
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text { text: modelData.name; color: "#1f2d27"; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { visible: text !== ""; text: modelData.aliases; color: "#93a39a"; font.pixelSize: page.em * 0.65; elide: Text.ElideRight; Layout.fillWidth: true }
                    }
                    Repeater { model: [Math.round(modelData.kcal), modelData.protein, modelData.carbs, modelData.fat, modelData.gi ? Math.round(modelData.gi) : "–"]
                               Text { required property var modelData; text: modelData; color: "#2f3e36"; Layout.preferredWidth: 3 * page.em; horizontalAlignment: Text.AlignRight } }
                }
            }
        }
    }
}
