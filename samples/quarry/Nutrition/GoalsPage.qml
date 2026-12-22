// Goals, the macro split, goal weight, and the AI's server and model with a connection test.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Nutrition

Flickable {
    id: page
    required property real em
    contentHeight: col.implicitHeight + 2 * em
    clip: true
    property string test: ""
    property bool testOk: false
    Connections { target: Nutrition; function onAiTested(ok, m) { page.testOk = ok; page.test = m } }
    readonly property var g: Nutrition.goals

    component Field: RowLayout {
        id: field
        property string label
        property string key
        property string suffix
        Layout.fillWidth: true
        Text { text: field.label; color: "#2f3e36"; Layout.preferredWidth: 9 * page.em }
        TextField { Layout.fillWidth: true; text: page.g[field.key]; inputMethodHints: Qt.ImhFormattedNumbersOnly
                    onEditingFinished: { const v = parseFloat(text); if (v >= 0) Nutrition.setGoal(field.key, v) } }
        Text { text: field.suffix; color: "#6b7c73"; Layout.preferredWidth: 2.5 * page.em }
    }

    ColumnLayout {
        id: col
        x: page.em; y: page.em
        width: Math.min(page.width - 2 * page.em, 40 * page.em)
        spacing: page.em
        Text { text: qsTr("Goals"); font.pixelSize: page.em * 1.5; font.bold: true; color: "#1f2d27" }
        Card {
            em: page.em
            title: qsTr("Each day")
            Layout.fillWidth: true
            Field { label: qsTr("Calories"); key: "kcal"; suffix: "kcal" }
            Field { label: qsTr("Protein"); key: "protein"; suffix: "%" }
            Field { label: qsTr("Carbs"); key: "carbs"; suffix: "%" }
            Field { label: qsTr("Fat"); key: "fat"; suffix: "%" }
            Field { label: qsTr("Fibre"); key: "fiber"; suffix: "g" }
            Field { label: qsTr("Goal weight"); key: "weight"; suffix: "kg" }
            Text {
                readonly property real sum: page.g.protein + page.g.carbs + page.g.fat
                text: sum === 100 ? qsTr("That's %1 g protein, %2 g carbs and %3 g fat.").arg(Math.round(page.g.kcal * page.g.protein / 400)).arg(Math.round(page.g.kcal * page.g.carbs / 400)).arg(Math.round(page.g.kcal * page.g.fat / 900))
                                  : qsTr("The split adds up to %1%, not 100%.").arg(sum)
                color: sum === 100 ? "#6b7c73" : "#b45309"; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
        }
        Card {
            em: page.em
            title: qsTr("AI")
            Layout.fillWidth: true
            Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: "#6b7c73"
                   text: qsTr("With a language model on your computer or network (Ollama, or any OpenAI-compatible server such as llama.cpp's), “Ask the AI” understands dishes and foods the database doesn't know. Without one, the built-in parser works offline.") }
            RowLayout {
                Layout.fillWidth: true
                Text { text: qsTr("Server"); color: "#2f3e36"; Layout.preferredWidth: 5 * page.em }
                TextField { id: url; Layout.fillWidth: true; text: page.g.aiUrl; inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase; onEditingFinished: Nutrition.setGoal("aiUrl", text.trim()) }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: qsTr("Model"); color: "#2f3e36"; Layout.preferredWidth: 5 * page.em }
                TextField { id: model; Layout.fillWidth: true; text: page.g.aiModel; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText; onEditingFinished: Nutrition.setGoal("aiModel", text.trim()) }
            }
            RowLayout {
                Button { text: qsTr("Test the connection"); onClicked: { page.test = qsTr("Trying…"); Nutrition.testAi(url.text, model.text) } }
                Text { text: page.test; color: page.testOk ? "#15803d" : "#b45309"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
        }
        Button { text: qsTr("Start again with the sample data"); onClicked: Nutrition.resetData() }
    }
}
