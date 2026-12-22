// The week's plan from the recipe book, with each day's total; fill the empty slots near the
// goal, or log today's plan.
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
    readonly property var recipeNames: ["—"].concat(Nutrition.recipes().map(r => r.name))
    readonly property var dayNames: [qsTr("Monday"), qsTr("Tuesday"), qsTr("Wednesday"), qsTr("Thursday"), qsTr("Friday"), qsTr("Saturday"), qsTr("Sunday")]
    property string note: ""

    ColumnLayout {
        id: col
        x: page.em; y: page.em
        width: page.width - 2 * page.em
        spacing: page.em
        Flow {
            Layout.fillWidth: true
            spacing: 0.5 * page.em
            Text { text: qsTr("Meal plan"); font.pixelSize: page.em * 1.5; font.bold: true; color: "#1f2d27"; width: Math.max(implicitWidth, col.width - fill.width - logPlan.width - page.em) }
            Button { id: fill; text: qsTr("Fill the empty slots"); onClicked: Nutrition.fillPlan() }
            Button { id: logPlan; text: qsTr("Log today's plan"); highlighted: true
                     onClicked: { const n = Nutrition.logTodaysPlan(); page.note = n ? qsTr("Logged %n meal(s) for today.", "", n) : qsTr("Nothing planned for today.") } }
        }
        Text { visible: page.note !== ""; text: page.note; color: "#15803d" }
        GridLayout {
            Layout.fillWidth: true
            columns: page.width >= 70 * page.em ? 4 : page.width >= 36 * page.em ? 2 : 1
            columnSpacing: page.em; rowSpacing: page.em
            Repeater {
                model: 7
                Card {
                    id: dayCard
                    required property int index
                    readonly property int rev: Nutrition.revision
                    readonly property real kcal: { rev; return Nutrition.plannedKcal(index) }
                    readonly property bool isToday: new Date().getDay() === (index + 1) % 7
                    em: page.em
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    border.color: isToday ? "#16a34a" : "#e3ebe6"
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: page.dayNames[dayCard.index] + (dayCard.isToday ? qsTr(" · today") : ""); font.bold: true; color: "#1f2d27"; Layout.fillWidth: true }
                        Text { text: Math.round(dayCard.kcal) + " kcal"; color: Math.abs(dayCard.kcal - Nutrition.goals.kcal) <= Nutrition.goals.kcal * 0.1 ? "#15803d" : "#6b7c73" }
                    }
                    Repeater {
                        model: Nutrition.mealTypes
                        ColumnLayout {
                            required property string modelData
                            Layout.fillWidth: true
                            spacing: 0
                            Text { text: modelData; color: "#6b7c73"; font.pixelSize: page.em * 0.75 }
                            ComboBox {
                                Layout.fillWidth: true
                                model: page.recipeNames
                                currentIndex: { dayCard.rev; return Math.max(0, page.recipeNames.indexOf(Nutrition.planned(dayCard.index, modelData))) }
                                onActivated: i => Nutrition.plan(dayCard.index, modelData, i > 0 ? page.recipeNames[i] : "")
                            }
                        }
                    }
                }
            }
        }
    }
}
