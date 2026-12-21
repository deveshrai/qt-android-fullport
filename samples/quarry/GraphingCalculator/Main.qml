// Graphing Calculator: a scientific calculator, a 2D graph of up to three functions of x,
// and a 3D surface z = f(x, y). Ported to Qt from the PeroxIDE sample of the same name.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import GraphingCalculator

ApplicationWindow {
    id: window
    width: 1280
    height: 800
    visible: true
    title: qsTr("Graphing Calculator")
    color: "#0b0e13"

    // Side by side on a tablet or desktop; stacked on a phone.
    readonly property bool wide: width >= 900

    // The keypad: rows of [label, role]. Change the keypad by editing this list.
    readonly property var keys: [
        [["sin", "fn"], ["cos", "fn"], ["tan", "fn"], ["π", "fn"], ["e", "fn"]],
        [["asin", "fn"], ["acos", "fn"], ["atan", "fn"], ["ln", "fn"], ["log", "fn"]],
        [["x²", "fn"], ["√", "fn"], ["^", "fn"], ["(", "fn"], [")", "fn"]],
        [["x", "fn"], ["y", "fn"], ["n!", "fn"], ["%", "fn"], ["Plot", "op"]],
        [["7", "digit"], ["8", "digit"], ["9", "digit"], ["÷", "op"], ["AC", "clear"]],
        [["4", "digit"], ["5", "digit"], ["6", "digit"], ["×", "op"], ["←", "clear"]],
        [["1", "digit"], ["2", "digit"], ["3", "digit"], ["−", "op"], ["Ans", "op"]],
        [["0", "digit"], [".", "digit"], ["EXP", "fn"], ["+", "op"], ["=", "accent"]]
    ]

    Calculator {
        id: calc
        onPlotRequested: (text, surface) => {
            if (surface) {
                plot.fnZ = text
                plot.mode = 1
            } else {
                plot.fn1 = text
                plot.mode = 0
            }
        }
    }

    GridLayout {
        anchors.fill: parent
        anchors.margins: 18
        columns: window.wide ? 2 : 1
        columnSpacing: 18
        rowSpacing: 18

        Card {
            id: calcCard
            Layout.preferredWidth: window.wide ? 400 : -1
            Layout.fillWidth: !window.wide
            Layout.fillHeight: window.wide
            Layout.preferredHeight: window.wide ? -1 : implicitHeight
            implicitHeight: 600

            // The display: DEG/RAD, Ans, the expression and the result.
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: display.implicitHeight + 28
                radius: 12
                border.width: 1
                border.color: "#0dffffff"
                gradient: Gradient {
                    GradientStop { position: 0; color: "#0e1219" }
                    GradientStop { position: 1; color: "#0a0d12" }
                }
                ColumnLayout {
                    id: display
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 8
                    RowLayout {
                        spacing: 8
                        Segmented {
                            items: ["DEG", "RAD"]
                            current: calc.degrees ? 0 : 1
                            onPicked: (index) => calc.degrees = index === 0
                        }
                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            text: calc.memo
                            color: "#6f7b90"
                            font.pixelSize: 13
                            elide: Text.ElideLeft
                        }
                    }
                    TextField {
                        id: expression
                        Layout.fillWidth: true
                        text: calc.expression
                        onTextEdited: calc.expression = text
                        onAccepted: calc.evaluate()
                        placeholderText: qsTr("Type an expression, e.g. 2sin(45)+√2")
                        placeholderTextColor: "#5a6478"
                        color: "#eef1f6"
                        font.pixelSize: 18
                        focus: Qt.platform.os !== "android" // no keyboard popping up on touch-only devices
                        inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                        background: Rectangle {
                            radius: 8
                            color: "#0d1016"
                            border.width: 1
                            border.color: expression.activeFocus ? "#4a7bff" : "#14ffffff"
                        }
                        Connections {
                            target: calc
                            // After a key, keep typing at the end.
                            function onExpressionChanged() { expression.cursorPosition = expression.text.length }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignRight
                        text: calc.result
                        color: calc.resultError ? "#ff8a8a" : "#ffffff"
                        font.pixelSize: 36
                        font.weight: Font.Bold
                        elide: Text.ElideLeft
                    }
                }
            }

            // The keypad: a Key per item of `keys`.
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: window.keys
                    RowLayout {
                        id: keyRow
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: keyRow.modelData
                            Key {
                                required property var modelData
                                Layout.fillWidth: true
                                label: modelData[0]
                                role: modelData[1]
                                onClicked: calc.keyPressed(label)
                            }
                        }
                    }
                }
            }

            Text {
                text: qsTr("HISTORY")
                color: "#7f8aa0"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                font.letterSpacing: 1
                visible: window.wide
            }
            ListView {
                id: historyList
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 80
                visible: window.wide
                clip: true
                model: calc.history
                delegate: ItemDelegate {
                    required property int index
                    required property string modelData
                    width: historyList.width
                    text: modelData
                    contentItem: Text {
                        text: parent.text
                        color: "#c8d0dc"
                        font.pixelSize: 14
                        elide: Text.ElideRight
                    }
                    background: Rectangle { color: parent.hovered ? "#10ffffff" : "transparent"; radius: 6 }
                    onClicked: calc.pickHistory(index)
                }
            }
        }

        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 320

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Segmented {
                    items: [qsTr("2D graph"), qsTr("3D surface")]
                    current: plot.mode
                    onPicked: (index) => plot.mode = index
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: plot.mode === 0 ? qsTr("Drag to pan · scroll or pinch to zoom · double-click to reset")
                                          : qsTr("Drag to turn · scroll or pinch to zoom · double-click to reset")
                    color: "#6f7b90"
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                Button { text: qsTr("Reset view"); onClicked: plot.resetView() }
                Button { text: qsTr("About"); onClicked: about.open() }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: plot.mode === 0
                FnField { Layout.fillWidth: true; dot: "#4c8dff"; error: plot.errors[0]; text: plot.fn1; onTextChanged: plot.fn1 = text }
                FnField { Layout.fillWidth: true; dot: "#ff9f43"; error: plot.errors[1]; text: plot.fn2; onTextChanged: plot.fn2 = text }
                FnField { Layout.fillWidth: true; dot: "#2ed47a"; error: plot.errors[2]; text: plot.fn3; onTextChanged: plot.fn3 = text }
            }
            FnField {
                Layout.fillWidth: true
                visible: plot.mode === 1
                dot: "#b07cff"
                label: "z ="
                error: plot.errors[3]
                text: plot.fnZ
                onTextChanged: plot.fnZ = text
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 12
                color: "#0a0d12"
                border.width: 1
                border.color: "#0dffffff"
                clip: true
                PlotItem {
                    id: plot
                    anchors.fill: parent
                }
                PinchHandler {
                    target: null
                    onScaleChanged: (delta) => plot.zoomAt(delta, centroid.position.x, centroid.position.y)
                }
            }
        }
    }

    Dialog {
        id: about
        anchors.centerIn: parent
        title: qsTr("About Graphing Calculator")
        modal: true
        standardButtons: Dialog.Ok
        Label {
            text: qsTr("<b>Graphing Calculator</b> 0.1.0<br>A scientific calculator, a 2D graph "
                       + "and a 3D surface.<br>Ported to Qt from the PeroxIDE sample, and built "
                       + "with Quarry on Android.")
            wrapMode: Text.WordWrap
        }
    }
}
