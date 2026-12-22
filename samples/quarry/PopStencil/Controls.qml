// The settings: style, tones, the subject, detail and layout.
import QtQuick
import QtQuick.Layouts
import PopStencil

ColumnLayout {
    id: controls
    property real em: 16
    spacing: 0.6 * em

    component Heading: Text {
        Layout.topMargin: 0.6 * controls.em
        color: "#8d8b99"
        font.weight: Font.DemiBold
        font.letterSpacing: 0.12 * controls.em
        font.pixelSize: 0.8 * controls.em
    }

    Heading { text: qsTr("STYLE") }
    GridLayout {
        Layout.fillWidth: true
        columns: 3
        columnSpacing: 0.6 * controls.em
        rowSpacing: 0.6 * controls.em
        Repeater {
            model: Studio.palettes
            PaletteChip {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                em: controls.em
                colors: modelData
                selected: index === Studio.palette
                onPicked: Studio.palette = index
            }
        }
    }

    Heading { text: qsTr("TONES") }
    Segmented {
        Layout.fillWidth: true
        em: controls.em
        items: ["2", "3", "4", "5"]
        current: Studio.tones - 2
        onPicked: index => Studio.tones = index + 2
    }

    Heading { text: qsTr("SUBJECT") }
    PopToggle {
        Layout.fillWidth: true
        em: controls.em
        text: qsTr("Cut out the subject")
        checked: Studio.cutOut
        onToggled: on => Studio.cutOut = on
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 0.6 * controls.em
        enabled: Studio.cutOut
        opacity: enabled ? 1 : 0.4
        PopSlider {
            Layout.fillWidth: true
            em: controls.em
            from: 0.02
            to: 0.98
            value: Studio.sensitivity
            onMoved: Studio.sensitivity = value
        }
        PopButton {
            em: controls.em
            primary: false
            text: qsTr("Auto")
            enabled: Studio.modelReady && Studio.hasPicture
            onClicked: Studio.autoSensitivity()
        }
    }

    Heading { text: qsTr("DETAIL") }
    RowLayout {
        Layout.fillWidth: true
        spacing: 0.6 * controls.em
        Text { text: qsTr("Fine"); color: "#b9b7c4" }
        PopSlider {
            Layout.fillWidth: true
            em: controls.em
            from: 0
            to: 6
            value: Studio.detail
            onMoved: Studio.detail = value
        }
        Text { text: qsTr("Bold"); color: "#b9b7c4" }
    }

    Heading { text: qsTr("LAYOUT") }
    Segmented {
        Layout.fillWidth: true
        em: controls.em
        items: [qsTr("Single"), qsTr("2 × 2 grid")]
        current: Studio.grid ? 1 : 0
        onPicked: index => Studio.grid = index === 1
    }
}
