// The panel: the machine beside the menu and options on a wide screen, one under the other
// on a phone. Pick a drink, make it yours, Brew: the beans grind, each layer pours in turn,
// and the finished cup steams until it cools.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1200
    height: 800
    visible: true
    title: qsTr("Barista")
    color: "#f6f1eb"
    palette.window: "#f6f1eb"
    palette.windowText: "#3b2a20"
    palette.base: "white"
    palette.text: "#3b2a20"
    palette.button: "#efe7de"
    palette.buttonText: "#3b2a20"
    palette.highlight: "#c2410c"
    palette.highlightedText: "white"
    palette.mid: "#e0d5ca"
    palette.dark: "#a89888"
    palette.light: "white"
    palette.midlight: "#e6ded5"
    palette.shadow: "#a89888"
    palette.alternateBase: "#faf6f1"
    palette.toolTipBase: "#3b2a20"
    palette.toolTipText: "white"
    palette.placeholderText: "#a89888"
    palette.brightText: "white"
    palette.link: "#c2410c"

    property string startDrink: ""
    property string startSize: ""
    property bool startBrewing: false

    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 40 * em

    property int drinkIndex: 3
    readonly property var drink: Coffee.menu[drinkIndex]
    property var options: Coffee.defaults()
    function setOption(key, value) { const o = Object.assign({}, options); o[key] = value; options = o }

    // Brewing.
    property string stage: "idle"   // idle, grinding, pouring, done
    property real elapsed: 0
    property real progress: 0
    property real steam: 0
    property real phase: 0
    property var brewRecipe: []
    property var brewOptions: options
    property real water: 1
    property real beans: 1
    readonly property bool busy: stage === "grinding" || stage === "pouring"
    readonly property string pouringNow: stage === "pouring" ? Coffee.pouring(brewRecipe, progress) : ""

    function brew() {
        if (busy) return
        const scale = [0.78, 1, 1.14][options.size]
        if (water < 0.12 * scale || beans < 0.06 * options.strength / 3) { stage = "idle"; status = qsTr("Refill me"); return }
        brewRecipe = Coffee.recipe(drink, options)
        brewOptions = options
        water -= 0.12 * scale
        beans -= 0.06 * options.strength / 3 + (options.extraShot ? 0.04 : 0)
        elapsed = 0
        progress = 0
        steam = 0
        stage = "grinding"
    }
    property string status: ""

    Timer {
        interval: 33
        repeat: true
        running: window.busy || window.steam > 0.01 || window.stage === "grinding"
        onTriggered: {
            const dt = interval / 1000
            window.phase += 0.12
            if (window.stage === "grinding") {
                window.elapsed += dt
                if (window.elapsed >= 1.5) window.stage = "pouring"
            } else if (window.stage === "pouring") {
                window.elapsed += dt
                window.progress = Math.min(1, window.progress + dt / 7)
                if (window.progress >= 1) { window.stage = "done"; window.steam = 1 }
            } else if (window.stage === "done") {
                window.steam = Math.max(0, window.steam - dt / 25) // it cools
            }
        }
    }

    Component.onCompleted: {
        const i = Coffee.menu.findIndex(d => d.name.toLowerCase() === startDrink.toLowerCase())
        if (i >= 0) drinkIndex = i
        const s = Coffee.sizes.findIndex(x => x.toLowerCase() === startSize.toLowerCase())
        if (s >= 0) setOption("size", s)
        if (startBrewing) brew()
    }

    Machine {
        id: machineView
        em: window.em
        parent: window.wide ? sideSlot : topSlot
        anchors.fill: parent
        busy: window.busy
        status: window.status !== "" && window.stage === "idle" ? window.status
              : window.stage === "grinding" ? qsTr("Grinding the beans")
              : window.stage === "pouring" ? Coffee.stepName(window.pouringNow)
              : window.stage === "done" ? (window.steam > 0.05 ? qsTr("Enjoy!") : qsTr("Cooled down")) : qsTr("Ready")
        detail: window.stage === "idle" ? Coffee.summary(window.drink, window.options) : Coffee.summary(Coffee.menu[window.drinkIndex], window.brewOptions)
        elapsed: window.elapsed
        progress: window.stage === "grinding" ? window.elapsed / 1.5 * 0.15 : window.stage === "pouring" ? 0.15 + window.progress * 0.85 : window.stage === "done" ? 1 : 0
        streaming: window.stage === "pouring" && window.pouringNow !== ""
        stream: window.pouringNow ? Coffee.color(window.pouringNow, window.brewOptions) : "transparent"
        cupLayers: window.stage === "idle" || window.stage === "grinding" ? [] : Coffee.layersAt(window.brewRecipe, window.progress, window.brewOptions)
        steam: window.steam
        phase: window.phase
        water: window.water
        beans: window.beans
        onRefill: { window.water = 1; window.beans = 1; window.status = "" }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: window.em
        spacing: window.em
        Item { id: sideSlot; visible: window.wide; Layout.preferredWidth: parent.width * 0.4; Layout.fillHeight: true }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: panel.implicitHeight
            clip: true
            ColumnLayout {
                id: panel
                width: parent.width
                spacing: window.em

                Item { id: topSlot; visible: !window.wide; Layout.fillWidth: true; Layout.preferredHeight: 24 * window.em }

                Text { text: qsTr("Menu"); font.bold: true; font.pixelSize: window.em * 1.1; color: "#3b2a20" }
                GridLayout {
                    Layout.fillWidth: true
                    columns: Math.max(2, Math.floor(width / (8.5 * window.em)))
                    columnSpacing: 0.6 * window.em
                    rowSpacing: 0.6 * window.em
                    Repeater {
                        model: Coffee.menu
                        DrinkTile {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            em: window.em
                            drink: modelData
                            options: window.options
                            selected: index === window.drinkIndex
                            enabled: !window.busy
                            onPicked: window.drinkIndex = index
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: opts.implicitHeight + 2 * window.em
                    radius: 0.8 * window.em
                    color: "white"
                    border.color: "#e7e1da"
                    GridLayout {
                        id: opts
                        anchors.fill: parent
                        anchors.margins: window.em
                        columns: 2
                        columnSpacing: window.em
                        rowSpacing: 0.6 * window.em
                        enabled: !window.busy

                        Label { text: qsTr("Size") }
                        Segmented { em: window.em; Layout.fillWidth: true; model: Coffee.sizes; current: window.options.size; onChosen: i => window.setOption("size", i) }
                        Label { text: qsTr("Strength") }
                        RowLayout {
                            Slider { Layout.fillWidth: true; from: 1; to: 5; stepSize: 1; snapMode: Slider.SnapAlways; value: window.options.strength; onMoved: window.setOption("strength", value) }
                            Label { text: Coffee.strengths[window.options.strength - 1]; Layout.preferredWidth: 6 * window.em }
                        }
                        Label { text: qsTr("Milk"); opacity: Coffee.hasMilk(window.drink) ? 1 : 0.4 }
                        Segmented { em: window.em; Layout.fillWidth: true; model: Coffee.milks; current: window.options.milk; enabled: Coffee.hasMilk(window.drink); opacity: enabled ? 1 : 0.4; onChosen: i => window.setOption("milk", i) }
                        Label { text: qsTr("Temperature") }
                        RowLayout {
                            Slider { Layout.fillWidth: true; from: 60; to: 85; stepSize: 1; value: window.options.temperature; onMoved: window.setOption("temperature", Math.round(value)) }
                            Label { text: window.options.temperature + "°C"; Layout.preferredWidth: 6 * window.em }
                        }
                        Label { text: qsTr("Sugar") }
                        Segmented { em: window.em; Layout.fillWidth: true; model: ["0", "1", "2", "3"]; current: window.options.sugar; onChosen: i => window.setOption("sugar", i) }
                        Label { text: qsTr("Extra shot") }
                        Switch { checked: window.options.extraShot; onToggled: window.setOption("extraShot", checked) }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: window.em
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text { text: Coffee.summary(window.drink, window.options); color: "#8a7b6f"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        Text { text: Coffee.money(Coffee.price(window.drink, window.options)); font.bold: true; font.pixelSize: window.em * 1.4; color: "#3b2a20" }
                    }
                    Button {
                        text: window.busy ? qsTr("Brewing…") : qsTr("Brew")
                        enabled: !window.busy
                        font.bold: true
                        implicitWidth: 8 * window.em
                        implicitHeight: 2.6 * window.em
                        onClicked: window.brew()
                        background: Rectangle { radius: 0.6 * window.em; color: parent.enabled ? (parent.down ? "#9a3412" : "#c2410c") : "#d6a48a" }
                        contentItem: Text { text: parent.text; color: "white"; font: parent.font; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    }
                }
            }
        }
    }
}
