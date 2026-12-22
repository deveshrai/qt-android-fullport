// A small rounded label: a card's label, a filter, a choice in the card panel.
import QtQuick

Rectangle {
    id: chip
    property alias text: label.text
    property color tint: Theme.accent
    property bool checkable: false
    property bool checked: true
    signal clicked()

    implicitWidth: label.implicitWidth + label.font.pixelSize * 1.2
    implicitHeight: label.implicitHeight + label.font.pixelSize * 0.5
    radius: height / 2
    color: checked ? Qt.alpha(tint, 0.16) : "transparent"
    border.width: checkable ? 1 : 0
    border.color: checked ? tint : Theme.line

    Text {
        id: label
        anchors.centerIn: parent
        color: chip.checked ? Qt.darker(chip.tint, 1.4) : Theme.muted
        font.pixelSize: fm.font.pixelSize * 0.85
        font.weight: Font.DemiBold
    }
    FontMetrics { id: fm }
    TapHandler { enabled: chip.checkable; onTapped: chip.clicked() }
}
