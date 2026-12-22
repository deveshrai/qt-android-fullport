// Now and next: temperature, sky and range; a sentence about what's coming; the next 24 hours;
// the week, each day's range on the week's scale; and the details.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: page
    required property real em
    required property var place
    required property var entry
    property string ageText: ""
    readonly property var fc: entry ? entry.fc : null
    readonly property var air: entry && entry.air ? entry.air.current : null
    readonly property var kind: fc ? Wx.describe(fc.current.weather_code, fc.current.is_day) : [4, ""]
    readonly property var colors: Wx.sky(kind[0])
    readonly property bool roomy: width >= 40 * em

    gradient: Gradient {
        GradientStop { position: 0; color: page.colors[0] }
        GradientStop { position: 1; color: page.colors[1] }
    }

    Text {
        anchors.centerIn: parent
        visible: !page.fc
        text: page.place ? qsTr("Getting the forecast for %1…").arg(page.place.name) : qsTr("Add a place")
        color: "#cbd5e1"
    }

    Flickable {
        anchors.fill: parent
        visible: page.fc !== null
        contentHeight: col.implicitHeight + 2 * page.em
        clip: true
        ColumnLayout {
            id: col
            x: page.em; y: page.em
            width: parent.width - 2 * page.em
            spacing: page.em

            // Now.
            RowLayout {
                Layout.fillWidth: true
                spacing: page.em
                Text { text: Wx.icon(page.kind[0]); font.pixelSize: page.em * 3.5 }
                ColumnLayout {
                    spacing: 0
                    Text { text: page.place ? page.place.name : ""; color: "white"; font.pixelSize: page.em * 1.3; font.bold: true }
                    Text { text: page.place ? page.place.region : ""; color: "#cbd5e1"; font.pixelSize: page.em * 0.75 }
                    Text { text: page.fc ? Wx.t(page.fc.current.temperature_2m) : ""; color: "white"; font.pixelSize: page.em * 3.6; font.weight: Font.Light }
                }
                ColumnLayout {
                    spacing: 0.2 * page.em
                    Layout.alignment: Qt.AlignBottom
                    Layout.fillWidth: true
                    Layout.minimumWidth: 4 * page.em
                    Text { text: page.kind[1]; color: "white"; font.pixelSize: page.em * 1.1; elide: Text.ElideRight; Layout.fillWidth: true }
                    Text { text: page.fc ? qsTr("Feels like %1").arg(Wx.t(page.fc.current.apparent_temperature)) : ""; color: "#cbd5e1" }
                    Text { text: page.fc ? qsTr("H %1 · L %2").arg(Wx.t(page.fc.daily.temperature_2m_max[0])).arg(Wx.t(page.fc.daily.temperature_2m_min[0])) : ""; color: "#cbd5e1" }
                }
            }
            // The summary, and how old the forecast is (under it: a phone has no room beside).
            Text { text: page.fc ? Wx.summary(page.fc) : ""; color: "#e2e8f0"; wrapMode: Text.Wrap; Layout.fillWidth: true; font.pixelSize: page.em * 0.95 }
            Text { visible: !!page.ageText; text: qsTr("Updated %1").arg(page.ageText); color: "#94a3b8"; font.pixelSize: page.em * 0.7; Layout.topMargin: -0.6 * page.em }

            // The next 24 hours.
            Panel {
                id: hoursPanel
                em: page.em
                title: qsTr("Next 24 hours")
                Layout.fillWidth: true
                readonly property var hours: page.fc ? Wx.next24(page.fc) : []
                Sparkline { Layout.fillWidth: true; Layout.preferredHeight: 4 * page.em; values: hoursPanel.hours.map(h => h.temp) }
                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 4.6 * page.em
                    orientation: ListView.Horizontal
                    clip: true
                    model: hoursPanel.hours
                    delegate: Column {
                        required property var modelData
                        width: 3.4 * page.em
                        spacing: 0.1 * page.em
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: Qt.formatTime(Wx.date(modelData.time), "HH:mm"); color: "#94a3b8"; font.pixelSize: page.em * 0.7 }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: Wx.icon(Wx.describe(modelData.code, modelData.day)[0]); font.pixelSize: page.em * 1.1 }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: Wx.t(modelData.temp); color: "white" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.chance >= 20 ? modelData.chance + "%" : " "; color: "#7dd3fc"; font.pixelSize: page.em * 0.65 }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: page.roomy ? 2 : 1
                columnSpacing: page.em
                rowSpacing: page.em

                // The week, each day's range on the week's scale.
                Panel {
                    id: weekPanel
                    em: page.em
                    title: qsTr("This week")
                    Layout.fillWidth: true
                    Layout.preferredWidth: page.roomy ? (col.width - page.em) / 2 : col.width
                    Layout.alignment: Qt.AlignTop
                    readonly property var d: page.fc ? page.fc.daily : null
                    readonly property real lo: d ? Math.min(...d.temperature_2m_min.slice(0, 7)) : 0
                    readonly property real hi: d ? Math.max(...d.temperature_2m_max.slice(0, 7)) : 1
                    Repeater {
                        model: weekPanel.d ? Math.min(7, weekPanel.d.time.length) : 0
                        RowLayout {
                            id: dayRow
                            required property int index
                            readonly property var week: weekPanel
                            Layout.fillWidth: true
                            spacing: 0.5 * page.em
                            Text { text: Wx.dayName(week.d.time[index], page.fc.current.time.slice(0, 10)); color: "white"; Layout.preferredWidth: 4.6 * page.em; elide: Text.ElideRight }
                            Text { text: Wx.icon(Wx.describe(week.d.weather_code[index], true)[0]) }
                            Text { text: week.d.precipitation_probability_max[index] >= 30 ? week.d.precipitation_probability_max[index] + "%" : ""; color: "#7dd3fc"; font.pixelSize: page.em * 0.7; Layout.preferredWidth: 2.2 * page.em }
                            Text { text: Wx.t(week.d.temperature_2m_min[index]); color: "#94a3b8"; Layout.preferredWidth: 2.4 * page.em; horizontalAlignment: Text.AlignRight }
                            Rectangle {
                                Layout.fillWidth: true
                                height: 0.35 * page.em
                                radius: height / 2
                                color: Qt.rgba(1, 1, 1, 0.1)
                                readonly property real span: Math.max(1, dayRow.week.hi - dayRow.week.lo)
                                Rectangle {
                                    x: parent.width * (dayRow.week.d.temperature_2m_min[dayRow.index] - dayRow.week.lo) / parent.span
                                    width: Math.max(height, parent.width * (dayRow.week.d.temperature_2m_max[dayRow.index] - dayRow.week.d.temperature_2m_min[dayRow.index]) / parent.span)
                                    height: parent.height
                                    radius: height / 2
                                    gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "#60a5fa" } GradientStop { position: 1; color: "#fbbf24" } }
                                }
                                Rectangle { // now, on today's bar
                                    visible: dayRow.index === 0
                                    x: parent.width * (page.fc.current.temperature_2m - dayRow.week.lo) / parent.span - width / 2
                                    width: 0.55 * page.em; height: width; radius: width / 2
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: "white"; border.color: "#0f172a"; border.width: 2
                                }
                            }
                            Text { text: Wx.t(week.d.temperature_2m_max[index]); color: "white"; Layout.preferredWidth: 2.4 * page.em }
                        }
                    }
                }

                // The details.
                GridLayout {
                    id: details
                    Layout.fillWidth: true
                    Layout.preferredWidth: page.roomy ? (col.width - page.em) / 2 : col.width
                    Layout.alignment: Qt.AlignTop
                    columns: 2
                    columnSpacing: page.em
                    rowSpacing: page.em
                    component Tile: Panel {
                        id: tile
                        property string big
                        property string small
                        em: page.em
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Text { text: tile.big; color: "white"; font.pixelSize: page.em * 1.4 }
                        Text { text: tile.small; color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true; font.pixelSize: page.em * 0.75 }
                    }
                    readonly property var c: page.fc ? page.fc.current : null
                    Tile { title: qsTr("Humidity"); big: details.c ? details.c.relative_humidity_2m + "%" : ""; small: details.c ? qsTr("Dew point %1").arg(Wx.t(details.c.dew_point_2m)) : "" }
                    Tile { title: qsTr("Wind"); big: details.c ? Wx.wind(details.c.wind_speed_10m) : ""; small: details.c ? qsTr("From the %1 · gusts %2").arg(Wx.compass(details.c.wind_direction_10m)).arg(Wx.wind(details.c.wind_gusts_10m)) : "" }
                    Tile { title: qsTr("Pressure"); big: details.c ? Wx.pressure(details.c.pressure_msl) : ""; small: page.fc ? Wx.pressureTrend(page.fc) : "" }
                    Tile { title: qsTr("UV index"); big: details.c ? Math.round(details.c.uv_index) + " · " + Wx.uvLevel(details.c.uv_index) : ""
                           small: page.fc ? qsTr("Sunrise %1 · sunset %2").arg(Qt.formatTime(Wx.date(page.fc.daily.sunrise[0]), "HH:mm")).arg(Qt.formatTime(Wx.date(page.fc.daily.sunset[0]), "HH:mm")) : "" }
                    Tile { title: qsTr("Visibility"); big: details.c ? (details.c.visibility / 1000).toFixed(details.c.visibility < 10000 ? 1 : 0) + " km" : ""; small: details.c && details.c.precipitation > 0 ? qsTr("%1 mm in the last hour").arg(details.c.precipitation) : qsTr("No precipitation") }
                    Tile { title: qsTr("Air quality"); big: page.air ? Math.round(page.air.us_aqi) + " · " + Wx.aqiLevel(page.air.us_aqi) : "–"; small: page.air ? qsTr("PM2.5 %1 µg/m³").arg(Math.round(page.air.pm2_5)) : qsTr("Not available") }
                }
            }
        }
    }
}
