// History: calories for 7 or 30 days against the goal, average macros, days on target, weight.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Nutrition

Flickable {
    id: page
    required property real em
    contentHeight: col.implicitHeight + 2 * em
    clip: true
    ScrollBar.vertical: ScrollBar {}
    property int days: 7
    readonly property var rows: Nutrition.revision >= 0 ? Nutrition.history(days) : null
    readonly property var logged: rows.filter(r => r.logged)
    readonly property real goal: Nutrition.goals.kcal
    function avg(k) { return logged.length ? logged.reduce((s, r) => s + r[k], 0) / logged.length : 0 }
    readonly property int onTarget: logged.filter(r => Math.abs(r.kcal - goal) <= goal * 0.1).length
    readonly property var weights: rows.filter(r => r.weight > 0)

    ColumnLayout {
        id: col
        x: page.em; y: page.em
        width: Math.min(page.width - 2 * page.em, 60 * page.em)
        spacing: page.em
        RowLayout {
            Text { text: qsTr("History"); font.pixelSize: page.em * 1.5; font.bold: true; color: "#1f2d27"; Layout.fillWidth: true }
            Repeater {
                model: [7, 30]
                Rectangle {
                    required property int modelData
                    width: 4.5 * page.em; height: 2 * page.em; radius: height / 2
                    color: page.days === modelData ? "#16a34a" : "#eef4f0"
                    Text { anchors.centerIn: parent; text: qsTr("%1 days").arg(modelData); color: page.days === modelData ? "white" : "#2f3e36" }
                    TapHandler { onTapped: page.days = modelData }
                }
            }
        }
        Card {
            em: page.em
            title: qsTr("Calories")
            Layout.fillWidth: true
            Canvas {
                id: bars
                Layout.fillWidth: true
                Layout.preferredHeight: 11 * page.em
                property var rows: page.rows
                onRowsChanged: requestPaint()
                onWidthChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    const n = rows.length, top = Math.max(page.goal * 1.3, ...rows.map(r => r.kcal)), h = height - 1.4 * page.em
                    const slot = width / n, bw = Math.max(2, slot * 0.6)
                    ctx.font = Math.round(page.em * 0.65) + "px sans-serif"
                    rows.forEach((r, i) => {
                        const bh = h * r.kcal / top
                        ctx.fillStyle = !r.logged ? "#eef4f0" : Math.abs(r.kcal - page.goal) <= page.goal * 0.1 ? "#16a34a" : r.kcal > page.goal ? "#f59e0b" : "#86efac"
                        ctx.fillRect(i * slot + (slot - bw) / 2, h - Math.max(bh, 2), bw, Math.max(bh, 2))
                        if (n <= 7 || i % 5 === 0) {
                            ctx.fillStyle = "#6b7c73"
                            const label = n <= 7 ? Qt.formatDate(new Date(r.day + "T00:00"), "ddd") : Qt.formatDate(new Date(r.day + "T00:00"), "d/M")
                            ctx.fillText(label, i * slot + slot / 2 - ctx.measureText(label).width / 2, height - 0.2 * page.em)
                        }
                    })
                    const gy = h - h * page.goal / top
                    ctx.strokeStyle = "#1f2d27"; ctx.setLineDash([4, 4]); ctx.lineWidth = 1
                    ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke()
                }
            }
            Text { text: qsTr("Dashed: your goal, %1 kcal. Green: within 10% of it.").arg(Math.round(page.goal)); color: "#6b7c73"; font.pixelSize: page.em * 0.75 }
        }
        GridLayout {
            Layout.fillWidth: true
            columns: page.width >= 40 * page.em ? 4 : 2
            columnSpacing: page.em; rowSpacing: page.em
            Repeater {
                model: [[qsTr("Average"), Math.round(page.avg("kcal")) + " kcal"], [qsTr("Protein"), Math.round(page.avg("protein")) + " g"],
                        [qsTr("Carbs"), Math.round(page.avg("carbs")) + " g"], [qsTr("Fat"), Math.round(page.avg("fat")) + " g"],
                        [qsTr("Days on target"), page.onTarget + " / " + page.logged.length], [qsTr("Fibre"), Math.round(page.avg("fiber")) + " g"],
                        [qsTr("Glycemic load"), Math.round(page.avg("gl"))],
                        [qsTr("Weight"), page.weights.length ? page.weights[page.weights.length - 1].weight.toFixed(1) + " kg" : "–"]]
                Card {
                    required property var modelData
                    em: page.em
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Text { text: modelData[0]; color: "#6b7c73"; font.pixelSize: page.em * 0.8 }
                    Text { text: modelData[1]; color: "#1f2d27"; font.pixelSize: page.em * 1.3; font.bold: true }
                }
            }
        }
        Card {
            em: page.em
            title: qsTr("Weight")
            Layout.fillWidth: true
            Canvas {
                Layout.fillWidth: true
                Layout.preferredHeight: 7 * page.em
                property var points: page.weights
                onPointsChanged: requestPaint()
                onWidthChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    if (points.length < 2) return
                    const goalW = Nutrition.goals.weight
                    const vals = points.map(p => p.weight).concat([goalW])
                    const lo = Math.min(...vals) - 0.5, hi = Math.max(...vals) + 0.5
                    const x = i => width * page.rows.indexOf(points[i]) / Math.max(1, page.rows.length - 1)
                    const y = v => height - (v - lo) / (hi - lo) * height
                    ctx.strokeStyle = "#16a34a"; ctx.lineWidth = 2.5
                    ctx.beginPath(); points.forEach((p, i) => i ? ctx.lineTo(x(i), y(p.weight)) : ctx.moveTo(x(i), y(p.weight))); ctx.stroke()
                    ctx.fillStyle = "#16a34a"
                    points.forEach((p, i) => { ctx.beginPath(); ctx.arc(x(i), y(p.weight), 3, 0, 2 * Math.PI); ctx.fill() })
                    ctx.strokeStyle = "#93a39a"; ctx.setLineDash([4, 4]); ctx.lineWidth = 1
                    ctx.beginPath(); ctx.moveTo(0, y(goalW)); ctx.lineTo(width, y(goalW)); ctx.stroke()
                }
            }
            RowLayout {
                Text { text: qsTr("Today's weight"); color: "#2f3e36" }
                TextField { id: weight; Layout.preferredWidth: 5 * page.em; inputMethodHints: Qt.ImhFormattedNumbersOnly; placeholderText: "kg" }
                Button { text: qsTr("Save"); enabled: parseFloat(weight.text) > 0; onClicked: { Nutrition.setWeight(Nutrition.today(), parseFloat(weight.text)); weight.text = "" } }
                Text { text: qsTr("Goal %1 kg (dashed)").arg(Nutrition.goals.weight); color: "#6b7c73" }
            }
        }
    }
}
