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

    // Side by side on a tablet or desktop. On a phone, one at a time: the calculator or
    // the graph, picked at the top (as the original's phone layout).
    readonly property bool wide: width >= 720
    property int mode: 0 // 0 the 2D graph, 1 the 3D surface
    property int pane: 0 // on a phone: 0 the calculator, 1 the graph

    // The keypad: rows of [label, role]. Change the keypad by editing this list.
    readonly property var keys: [
        [["sin", "fn"], ["cos", "fn"], ["tan", "fn"], ["π", "fn"], ["e", "fn"]],
        [["asin", "fn"], ["acos", "fn"], ["atan", "fn"], ["ln", "fn"], ["log", "fn"]],
        [["x²", "fn"], ["√", "fn"], ["^", "fn"], ["(", "fn"], [")", "fn"]],
        [["x", "fn"], ["y", "fn"], ["n!", "fn"], ["%", "fn"], ["Plot", "op"]],
        [["7", "digit"], ["8", "digit"], ["9", "digit"], ["÷", "op"], ["AC", "clear"]],
        [["4", "digit"], ["5", "digit"], ["6", "digit"], ["×", "op"], ["DEL", "clear"]],
        [["1", "digit"], ["2", "digit"], ["3", "digit"], ["−", "op"], ["Ans", "op"]],
        [["0", "digit"], [".", "digit"], ["EXP", "fn"], ["+", "op"], ["=", "accent"]]
    ]

    // The command line: --calc EXPRESSION and --3d [z = f(x, y)] (see main.cpp).
    property var startCalculations: []
    property string startSurface: ""
    property bool startWithSurface: false
    Component.onCompleted: {
        for (const e of startCalculations) {
            calc.expression = e
            calc.evaluate()
        }
        if (startWithSurface) mode = 1
    }

    Calculator {
        id: calc
        onPlotRequested: (text, surface) => {
            if (surface) {
                surface.expression = text
                window.mode = 1
            } else {
                plot.fn1 = text
                window.mode = 0
            }
            window.pane = 1
        }
    }

    GridLayout {
        anchors.fill: parent
        anchors.margins: window.wide ? 18 : 8
        columns: window.wide ? 2 : 1
        columnSpacing: 18
        rowSpacing: 8

        RowLayout {
            visible: !window.wide
            Layout.fillWidth: true
            Segmented {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                Layout.maximumWidth: implicitWidth
                items: [qsTr("Calculator"), qsTr("Graph")]
                current: window.pane
                onPicked: (index) => window.pane = index
            }
            Item { Layout.fillWidth: true }
            Button { text: qsTr("About"); onClicked: about.open() }
        }

        Card {
            id: calcCard
            visible: window.wide || window.pane === 0
            Layout.preferredWidth: window.wide ? 400 : -1
            Layout.fillWidth: !window.wide
            Layout.fillHeight: true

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

            // The keypad: a Key per item of `keys`. Keys are 46 high where there's room and
            // shrink (to 30) where there isn't: a phone's or a foldable's large text.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.maximumHeight: implicitHeight
                spacing: 8
                Repeater {
                    model: window.keys
                    RowLayout {
                        id: keyRow
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 8
                        Repeater {
                            model: keyRow.modelData
                            Key {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 30
                                label: modelData[0]
                                role: modelData[1]
                                onClicked: calc.keyPressed(label)
                            }
                        }
                    }
                }
            }

            Text {
                visible: historyList.height > 30
                text: qsTr("HISTORY")
                color: "#7f8aa0"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                font.letterSpacing: 1
            }
            ListView {
                id: historyList
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 0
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
            visible: window.wide || window.pane === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 320

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Segmented {
                    items: [qsTr("2D graph"), qsTr("3D surface")]
                    current: window.mode
                    onPicked: (index) => window.mode = index
                }
                Item { Layout.fillWidth: true; visible: !hint.visible }
                Text {
                    id: hint
                    visible: window.wide
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: window.mode === 0 ? qsTr("Drag to pan · scroll or pinch to zoom · double-click to reset")
                                          : qsTr("Drag to turn · two fingers or right-drag to slide · scroll or pinch to zoom")
                    color: "#6f7b90"
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                Button { text: window.wide ? qsTr("Reset view") : qsTr("Reset"); onClicked: window.mode === 0 ? plot.resetView() : surface.resetView() }
                Button { text: qsTr("About"); visible: window.wide; onClicked: about.open() }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: window.wide ? 3 : 1
                columnSpacing: 10
                rowSpacing: 8
                visible: window.mode === 0
                FnField { Layout.fillWidth: true; dot: "#4c8dff"; error: plot.errors[0]; text: plot.fn1; onTextChanged: plot.fn1 = text }
                FnField { Layout.fillWidth: true; dot: "#ff9f43"; error: plot.errors[1]; text: plot.fn2; onTextChanged: plot.fn2 = text }
                FnField { Layout.fillWidth: true; dot: "#2ed47a"; error: plot.errors[2]; text: plot.fn3; onTextChanged: plot.fn3 = text }
            }
            FnField {
                Layout.fillWidth: true
                visible: window.mode === 1
                dot: "#b07cff"
                label: "z ="
                error: surface.info === "" && text.trim() !== ""
                text: surface.expression
                onTextChanged: surface.expression = text
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 12
                color: "#0a0d12"
                border.width: 1
                border.color: "#0dffffff"
                clip: true
                // The 2D graph (QPainter). It also checks the functions for the fields.
                PlotItem {
                    id: plot
                    objectName: "plot"
                    anchors.fill: parent
                    visible: window.mode === 0
                }
                // The 3D surface, drawn by the GPU.
                SurfaceView {
                    id: surface
                    anchors.fill: parent
                    visible: window.mode === 1
                    expression: window.startSurface !== "" ? window.startSurface : "sin(sqrt(x^2 + y^2))"
                    Repeater {
                        model: ["x", "y", "z"]
                        Text {
                            required property string modelData
                            required property int index
                            x: surface.axisNames[index].x - 4
                            y: surface.axisNames[index].y - 8
                            text: modelData
                            color: "#7f8aa0"
                            font.pixelSize: 13
                        }
                    }
                    Text {
                        anchors.left: parent.left
                        anchors.bottom: parent.bottom
                        anchors.margins: 14
                        text: surface.info
                        color: "#7f8aa0"
                        font.pixelSize: 13
                    }
                }
                PinchHandler {
                    target: null
                    onScaleChanged: (delta) => window.mode === 0 ? plot.zoomAt(delta, centroid.position.x, centroid.position.y)
                                                               : surface.zoomBy(delta)
                    onTranslationChanged: (delta) => { if (window.mode === 1) surface.slideBy(delta.x, delta.y) }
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
                       + "with Quarry on Android.<br><br>Free to use in your own apps: MIT or "
                       + "Apache-2.0 license (LICENSE.txt).<br>Made with Qt, under the LGPL version 3.")
            wrapMode: Text.WordWrap
        }
    }
}
