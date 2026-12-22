// A card on the board: labels, title, due date (red when late, amber when close), checklist
// progress and who's on it. Tap opens it; press and hold (or drag with a mouse) carries it.
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: item
    required property real em
    required property var card
    signal clicked()
    signal dragStarted(point pos)
    signal dragMoved(point pos)
    signal dragEnded()

    implicitHeight: content.implicitHeight + 1.2 * em
    radius: 0.45 * em
    color: Theme.surface
    border.color: area.dragging ? Theme.accent : Theme.line
    opacity: area.dragging ? 0.4 : 1

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 0.6 * item.em
        spacing: 0.35 * item.em

        Flow {
            Layout.fillWidth: true
            spacing: 0.3 * item.em
            visible: item.card.labels.length > 0
            Repeater {
                model: item.card.labels
                Chip { required property var modelData; text: modelData.name; tint: modelData.color }
            }
        }
        Text { text: item.card.title; wrapMode: Text.Wrap; color: Theme.text; Layout.fillWidth: true }
        RowLayout {
            Layout.fillWidth: true
            visible: item.card.due !== "" || item.card.checksTotal > 0 || item.card.personInitials !== ""
            spacing: 0.5 * item.em
            Text {
                visible: item.card.due !== ""
                text: Qt.formatDate(new Date(item.card.due + "T00:00:00"), "d MMM")
                color: item.card.dueState === "late" ? Theme.late : item.card.dueState === "soon" ? Theme.soon : Theme.muted
                font.bold: item.card.dueState !== ""
            }
            Text {
                visible: item.card.checksTotal > 0
                text: "☰ " + item.card.checksDone + "/" + item.card.checksTotal
                color: item.card.checksDone === item.card.checksTotal ? "#16a34a" : Theme.muted
            }
            Item { Layout.fillWidth: true }
            Rectangle {
                visible: item.card.personInitials !== ""
                width: 1.6 * item.em; height: width; radius: width / 2
                color: item.card.personColor || Theme.accent
                Text { anchors.centerIn: parent; text: item.card.personInitials; color: "white"; font.pixelSize: item.em * 0.55; font.bold: true }
            }
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        property bool dragging: false
        property point pressPos
        pressAndHoldInterval: 400
        function begin(mouse) {
            dragging = true
            preventStealing = true
            item.dragStarted(Qt.point(mouse.x, mouse.y))
        }
        onPressed: mouse => pressPos = Qt.point(mouse.x, mouse.y)
        onPressAndHold: mouse => begin(mouse) // touch: hold, then move
        onPositionChanged: mouse => {
            if (dragging) {
                item.dragMoved(Qt.point(mouse.x, mouse.y))
            } else if (mouse.source === Qt.MouseEventNotSynthesized
                       && Math.hypot(mouse.x - pressPos.x, mouse.y - pressPos.y) > 8) {
                begin(mouse) // a real mouse drags straight away
            }
        }
        onReleased: {
            if (dragging) {
                dragging = false
                preventStealing = false
                item.dragEnded()
            }
        }
        onCanceled: { if (dragging) { dragging = false; preventStealing = false; item.dragEnded() } }
        onClicked: if (!dragging) item.clicked()
    }
}
