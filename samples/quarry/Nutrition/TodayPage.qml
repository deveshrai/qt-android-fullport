// Today: write a meal in your own words, check what it was understood as (and change it),
// see its Nutrition Facts, log it; the day's calories, macros and glycemic load; its meals.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Nutrition

Flickable {
    id: page
    required property real em
    contentHeight: grid.implicitHeight + 2 * em
    clip: true
    ScrollBar.vertical: ScrollBar {}

    readonly property int rev: Nutrition.revision
    readonly property var goals: Nutrition.goals
    readonly property string day: rev >= 0 ? Nutrition.today() : ""
    readonly property var day_: rev >= 0 ? Nutrition.dayTotals(day) : null
    readonly property var dayMeals: rev >= 0 ? Nutrition.meals(day) : null

    // The meal being written.
    property var items: []
    property string recipe: ""
    property var unknown: []
    property string source: ""
    property string aiMessage: ""
    property int mealType: { const h = new Date().getHours(); return h < 11 ? 0 : h < 15 ? 1 : h < 21 ? 2 : 3 }
    readonly property var draft: Nutrition.totals(items)

    function take(u) { items = u.items; recipe = u.recipe; unknown = u.unknown; source = u.source; aiMessage = "" }
    function setItem(i, it) { const l = items.slice(); l[i] = it; items = l }
    Connections {
        target: Nutrition
        function onUnderstood(u) { page.take(u) }
        function onAiFailed(m) { page.aiMessage = m }
    }

    function grams(goalPct, perGram) { return goals.kcal * goalPct / 100 / perGram }
    function glColor(level) { return ["#16a34a", "#d97706", "#dc2626"][level] }

    GridLayout {
        id: grid
        x: page.em; y: page.em
        width: page.width - 2 * page.em
        columns: page.width >= 60 * page.em ? 2 : 1
        columnSpacing: page.em
        rowSpacing: page.em

        // Left: the composer and its label.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: page.em

            Card {
                em: page.em
                title: qsTr("Log a meal")
                Layout.fillWidth: true
                Flow {
                    Layout.fillWidth: true
                    spacing: 0.3 * page.em
                    Repeater {
                        model: Nutrition.mealTypes
                        Rectangle {
                            required property string modelData
                            required property int index
                            width: typeText.implicitWidth + 1.4 * page.em; height: 2 * page.em; radius: height / 2
                            color: page.mealType === index ? "#16a34a" : "#eef4f0"
                            Text { id: typeText; anchors.centerIn: parent; text: modelData; color: page.mealType === index ? "white" : "#2f3e36" }
                            TapHandler { onTapped: page.mealType = index }
                        }
                    }
                }
                TextArea {
                    id: words
                    Layout.fillWidth: true
                    Layout.preferredHeight: 4.5 * page.em
                    wrapMode: TextEdit.Wrap
                    placeholderText: qsTr("What did you eat? “two scrambled eggs, a slice of sourdough with butter and a flat white”")
                    background: Rectangle { radius: 0.5 * page.em; color: "#f7faf8"; border.color: words.activeFocus ? "#16a34a" : "#dbe5df" }
                }
                RowLayout {
                    Button { text: qsTr("Understand"); highlighted: true; enabled: words.text.trim() !== ""; onClicked: page.take(Nutrition.understand(words.text)) }
                    Button { text: Nutrition.aiBusy ? qsTr("Asking…") : qsTr("Ask the AI"); enabled: words.text.trim() !== "" && !Nutrition.aiBusy
                             onClicked: { page.aiMessage = ""; Nutrition.understandWithAi(words.text) } }
                    Item { Layout.fillWidth: true }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: "#6b7c73"
                    visible: text !== ""
                    text: page.aiMessage || (page.items.length ? qsTr("Understood by %1").arg(page.source) + (page.recipe ? qsTr(" · recognised as %1").arg(page.recipe) : "")
                                              + (page.unknown.length ? qsTr(" · didn't understand: %1").arg(page.unknown.join(", ")) : "") : "")
                }
                // Each item, editable.
                Repeater {
                    model: page.items
                    RowLayout {
                        id: itemRow
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 0.3 * page.em
                        TextField { Layout.fillWidth: true; Layout.minimumWidth: 6 * page.em; text: itemRow.modelData.name
                                    onEditingFinished: if (text !== itemRow.modelData.name) page.setItem(itemRow.index, Nutrition.renamed(itemRow.modelData, text)) }
                        TextField { Layout.preferredWidth: 3.6 * page.em; text: Number(itemRow.modelData.amount.toFixed(2)).toString(); inputMethodHints: Qt.ImhFormattedNumbersOnly
                                    horizontalAlignment: Text.AlignRight
                                    onEditingFinished: { const v = parseFloat(text); if (v > 0) page.setItem(itemRow.index, Nutrition.withAmount(itemRow.modelData, v, itemRow.modelData.unit)) } }
                        ComboBox { Layout.preferredWidth: 6 * page.em; model: Nutrition.units; currentIndex: itemRow.modelData.unit
                                   onActivated: i => page.setItem(itemRow.index, Nutrition.withAmount(itemRow.modelData, itemRow.modelData.amount, i)) }
                        Text { Layout.preferredWidth: 4.2 * page.em; horizontalAlignment: Text.AlignRight; text: Math.round(itemRow.modelData.kcal) + " kcal"; color: "#2f3e36" }
                        Text { text: "×"; color: "#93a39a"; font.pixelSize: page.em * 1.3
                               TapHandler { onTapped: { const l = page.items.slice(); l.splice(itemRow.index, 1); page.items = l } } }
                    }
                }
                RowLayout {
                    visible: page.items.length > 0
                    Layout.fillWidth: true
                    Text { text: qsTr("%1 kcal · P %2 g · C %3 g · F %4 g · GL %5").arg(Math.round(page.draft.kcal)).arg(Math.round(page.draft.protein))
                                 .arg(Math.round(page.draft.carbs)).arg(Math.round(page.draft.fat)).arg(Math.round(page.draft.gl)); color: "#1f2d27"; font.bold: true
                           Layout.fillWidth: true; wrapMode: Text.Wrap }
                    Button {
                        text: qsTr("Log %1").arg(Nutrition.mealTypes[page.mealType].toLowerCase())
                        highlighted: true
                        onClicked: {
                            Nutrition.logMeal(Nutrition.mealTypes[page.mealType], words.text, page.items, page.recipe, page.source)
                            words.text = ""; page.items = []; page.recipe = ""; page.unknown = []
                        }
                    }
                }
            }

            // Nutrition Facts for the meal being written.
            Card {
                visible: page.items.length > 0
                em: page.em
                Layout.fillWidth: true
                Rectangle {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 22 * page.em
                    implicitHeight: facts.implicitHeight + page.em
                    border.color: "black"; border.width: 2
                    ColumnLayout {
                        id: facts
                        anchors.fill: parent
                        anchors.margins: 0.5 * page.em
                        spacing: 0.15 * page.em
                        Text { text: qsTr("Nutrition Facts"); font.pixelSize: page.em * 1.6; font.weight: Font.Black; color: "black" }
                        Rectangle { Layout.fillWidth: true; height: 1; color: "black" }
                        Text { text: qsTr("This meal, %1 g").arg(Math.round(page.draft.grams)); color: "black" }
                        Rectangle { Layout.fillWidth: true; height: 0.5 * page.em; color: "black" }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: qsTr("Calories"); font.pixelSize: page.em * 1.3; font.weight: Font.Black; color: "black"; Layout.fillWidth: true }
                            Text { text: Math.round(page.draft.kcal); font.pixelSize: page.em * 1.6; font.weight: Font.Black; color: "black" }
                        }
                        Rectangle { Layout.fillWidth: true; height: 3; color: "black" }
                        Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignRight; text: qsTr("% Daily Value*"); font.bold: true; color: "black"; font.pixelSize: page.em * 0.75 }
                        Repeater {
                            model: Nutrition.label(page.draft)
                            ColumnLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 0.1 * page.em
                                Rectangle { Layout.fillWidth: true; height: 1; color: "black" }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.leftMargin: modelData.indent ? page.em : 0; text: "<b>" + (modelData.bold ? modelData.name : "") + "</b>" + (modelData.bold ? "" : modelData.name) + " " + modelData.amount
                                           textFormat: Text.StyledText; color: "black"; Layout.fillWidth: true }
                                    Text { text: modelData.dv; font.bold: true; color: "black" }
                                }
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 0.4 * page.em; color: "black" }
                        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; font.pixelSize: page.em * 0.65; color: "black"
                               text: qsTr("* The % Daily Value tells you how much a nutrient in a serving contributes to a daily diet. 2,000 calories a day is used for general nutrition advice.") }
                    }
                }
            }
        }

        // Right: the day.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: page.em

            Card {
                em: page.em
                title: qsTr("Today")
                Layout.fillWidth: true
                // The ring beside the macros, or above them in a narrow card.
                GridLayout {
                    id: dayGrid
                    Layout.fillWidth: true
                    columns: width >= 20 * page.em ? 2 : 1
                    columnSpacing: page.em
                    rowSpacing: 0.6 * page.em
                    Ring { Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 9 * page.em; Layout.preferredHeight: 9 * page.em; em: page.em; value: page.day_.kcal; goal: page.goals.kcal }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0.4 * page.em
                        Repeater {
                            model: [[qsTr("Protein"), page.day_.protein, page.grams(page.goals.protein, 4), "#0ea5e9"],
                                    [qsTr("Carbs"), page.day_.carbs, page.grams(page.goals.carbs, 4), "#f59e0b"],
                                    [qsTr("Fat"), page.day_.fat, page.grams(page.goals.fat, 9), "#a855f7"],
                                    [qsTr("Fibre"), page.day_.fiber, page.goals.fiber, "#16a34a"]]
                            ColumnLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 0.1 * page.em
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: modelData[0]; color: "#2f3e36"; Layout.fillWidth: true }
                                    Text { text: Math.round(modelData[1]) + " / " + Math.round(modelData[2]) + " g"; color: "#6b7c73" }
                                }
                                Rectangle {
                                    Layout.fillWidth: true; height: 0.45 * page.em; radius: height / 2; color: "#eef4f0"
                                    Rectangle { width: parent.width * Math.min(1, modelData[1] / Math.max(1, modelData[2])); height: parent.height; radius: height / 2; color: modelData[3] }
                                }
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    textFormat: Text.StyledText
                    color: "#2f3e36"
                    text: qsTr("Glycemic load <b><font color='%1'>%2</font></b> (%3)").arg(page.glColor(Nutrition.dayLevel(page.day_.gl))).arg(Math.round(page.day_.gl))
                          .arg([qsTr("low"), qsTr("medium"), qsTr("high")][Nutrition.dayLevel(page.day_.gl)])
                          + (page.day_.gi >= 0 ? qsTr(" · average GI %1").arg(Math.round(page.day_.gi)) : "")
                }
            }

            Text { visible: page.dayMeals.length === 0; text: qsTr("Nothing logged yet today."); color: "#6b7c73" }
            Repeater {
                model: page.dayMeals
                Card {
                    id: mealCard
                    required property var modelData
                    required property int index
                    em: page.em
                    Layout.fillWidth: true
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "<b>" + mealCard.modelData.type + "</b>  " + mealCard.modelData.time; textFormat: Text.StyledText; color: "#1f2d27"; Layout.fillWidth: true }
                        Rectangle {
                            readonly property int level: Nutrition.mealLevel(mealCard.modelData.totals.gl)
                            radius: 0.3 * page.em; color: Qt.lighter(page.glColor(level), 1.9)
                            implicitWidth: glText.implicitWidth + 0.8 * page.em; implicitHeight: glText.implicitHeight + 0.2 * page.em
                            Text { id: glText; anchors.centerIn: parent; text: "GL " + Math.round(mealCard.modelData.totals.gl); color: page.glColor(parent.level); font.bold: true; font.pixelSize: page.em * 0.75 }
                        }
                        Text { text: Math.round(mealCard.modelData.totals.kcal) + " kcal"; font.bold: true; color: "#1f2d27" }
                        Text { text: "×"; color: "#93a39a"; font.pixelSize: page.em * 1.2
                               TapHandler { onTapped: Nutrition.removeMeal(page.day, mealCard.index) } }
                    }
                    Text { visible: text !== ""; text: mealCard.modelData.recipe || mealCard.modelData.text; color: "#6b7c73"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Repeater {
                        model: mealCard.modelData.items
                        RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            Text { text: modelData.name; color: "#2f3e36"; Layout.fillWidth: true; elide: Text.ElideRight }
                            Text { text: Math.round(modelData.grams) + " g"; color: "#93a39a" }
                            Text { text: "GL " + Math.round(modelData.gl); color: "#93a39a"; Layout.preferredWidth: 3 * page.em; horizontalAlignment: Text.AlignRight }
                            Text { text: Math.round(modelData.kcal); color: "#2f3e36"; Layout.preferredWidth: 3 * page.em; horizontalAlignment: Text.AlignRight }
                        }
                    }
                }
            }
        }
    }
}
