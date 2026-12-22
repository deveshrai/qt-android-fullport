// Units, how often to refresh, and official alerts.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    required property real em
    required property var settings
    color: "#0b1220"

    component Choice: RowLayout {
        id: choice
        property string label
        property var options: []
        property int current: 0
        signal chosen(int i)
        Layout.fillWidth: true
        Text { text: choice.label; color: "#e5e7eb"; Layout.preferredWidth: 9 * page.em }
        Repeater {
            model: choice.options
            Button {
                required property string modelData
                required property int index
                text: modelData
                checkable: true
                checked: index === choice.current
                onClicked: choice.chosen(index)
            }
        }
        Item { Layout.fillWidth: true }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: col
            x: page.em; y: page.em
            width: Math.min(parent.width - 2 * page.em, 44 * page.em)
            spacing: page.em
            Text { text: qsTr("Settings"); color: "white"; font.bold: true; font.pixelSize: page.em * 1.3 }
            Choice { label: qsTr("Temperature"); options: ["°C", "°F"]; current: page.settings.tempUnit; onChosen: i => page.settings.tempUnit = i }
            Choice { label: qsTr("Wind"); options: ["km/h", "mph", "m/s", "kn"]; current: page.settings.windUnit; onChosen: i => page.settings.windUnit = i }
            Choice { label: qsTr("Pressure"); options: ["hPa", "inHg"]; current: page.settings.pressureUnit; onChosen: i => page.settings.pressureUnit = i }
            Choice { label: qsTr("Refresh every"); options: ["10 min", "15 min", "30 min", "60 min"]; current: [10, 15, 30, 60].indexOf(page.settings.refreshMinutes); onChosen: i => page.settings.refreshMinutes = [10, 15, 30, 60][i] }
            RowLayout {
                Text { text: qsTr("Official alerts (US)"); color: "#e5e7eb"; Layout.preferredWidth: 9 * page.em }
                Switch { checked: page.settings.officialAlerts; onToggled: page.settings.officialAlerts = checked }
            }
            Text {
                Layout.topMargin: page.em
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: "#64748b"
                text: qsTr("Forecasts, geocoding, air quality and history: Open-Meteo. Alerts: NOAA National Weather Service. Radar: RainViewer over OpenStreetMap. Airports: aviationweather.gov. No service needs a key. A Qt Quick port of the PeroxIDE sample Weather.")
            }
        }
    }
}
