// A palette to pick: its background with its five tones, and its name.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: chip
    property var colors: ({ name: "", background: "black", tones: [] })
    property bool selected: false
    property real em: 16
    signal picked()

    implicitHeight: 5.2 * em
    radius: 0.7 * em
    color: tap.pressed ? "#24232a" : "#1a191f"
    border.width: selected ? 2 : 1
    border.color: selected ? "#ff3d8b" : "#2a2931"
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0.5 * chip.em
        spacing: 0.3 * chip.em
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 0.4 * chip.em
            color: chip.colors.background
            RowLayout {
                anchors.fill: parent
                anchors.margins: 0.25 * chip.em
                spacing: 0.2 * chip.em
                Repeater {
                    model: chip.colors.tones
                    Rectangle {
                        required property color modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: width / 2
                        color: modelData
                    }
                }
            }
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: chip.colors.name
            color: chip.selected ? "white" : "#d6d4de"
            font.weight: chip.selected ? Font.DemiBold : Font.Normal
        }
    }
    TapHandler { id: tap; onTapped: chip.picked() }
}
