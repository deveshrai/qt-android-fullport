// The viewer: a photo at full size, upright (its EXIF orientation, then the app's turns).
// Favourite, turn, add to an album, details, delete (it asks twice). Arrow keys, Escape,
// F and I work, and taps on the sides on a phone. Details beside it on a wide screen, over
// it on a phone.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PhotoOrganizer

Rectangle {
    id: viewer
    property real em: 16
    property bool wide: true
    property int pid: -1
    property bool details: wide
    property bool deleteArmed: false
    signal pickAlbum(var ids)

    readonly property var info: pid >= 0 && Library.revision >= 0 ? Library.info(pid) : ({})
    readonly property int position: pid >= 0 && Library.revision >= 0 ? Library.positionOf(pid) : -1
    readonly property int turns: pid >= 0 && Library.revision >= 0 ? Library.turns(pid) : 0
    readonly property bool favorite: pid >= 0 && Library.revision >= 0 && Library.isFavorite(pid)

    function show(id, withDetails) { if (id < 0) return; pid = id; details = wide || withDetails; deleteArmed = false; visible = true; forceActiveFocus() }
    function close() { visible = false; pid = -1 }
    function step(by) {
        const next = Library.idAt(position + by)
        if (next >= 0) { pid = next; deleteArmed = false }
    }

    visible: false
    color: "black"
    z: 5
    focus: visible
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape || event.key === Qt.Key_Back) close()
        else if (event.key === Qt.Key_Right) step(1)
        else if (event.key === Qt.Key_Left) step(-1)
        else if (event.key === Qt.Key_F) Library.toggleFavorite(pid)
        else if (event.key === Qt.Key_I) details = !details
        else return
        event.accepted = true
    }
    // Clicks don't go through to the grid.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: wheel => wheel.accepted = true }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        Item {
            id: stage
            Layout.fillWidth: true
            Layout.fillHeight: true

            // The thumbnail at once, the full picture over it when it's ready.
            Item {
                id: frame
                anchors.fill: parent
                anchors.topMargin: 3.6 * viewer.em
                anchors.bottomMargin: 2.2 * viewer.em
                readonly property bool sideways: viewer.turns % 2 === 1
                Image { // the thumbnail: turned already
                    anchors.fill: parent
                    visible: full.status !== Image.Ready
                    source: viewer.pid >= 0 && Library.revision >= 0 ? Library.thumb(viewer.pid) : ""
                    sourceSize: Qt.size(320, 320)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
                Image {
                    id: full
                    anchors.centerIn: parent
                    width: frame.sideways ? frame.height : frame.width
                    height: frame.sideways ? frame.width : frame.height
                    rotation: 90 * viewer.turns
                    source: viewer.pid >= 0 ? Library.url(viewer.pid) : ""
                    sourceSize: Qt.size(2560, 2560)
                    fillMode: Image.PreserveAspectFit
                    autoTransform: true
                    asynchronous: true
                }
            }

            // Taps on the sides (a phone has no arrow keys).
            TapHandler {
                onTapped: point => {
                    if (point.position.x < stage.width / 4) viewer.step(-1)
                    else if (point.position.x > stage.width * 3 / 4) viewer.step(1)
                }
            }

            RowLayout {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 0.72 * viewer.em
                spacing: 0.4 * viewer.em
                ActionButton { em: viewer.em; dark: true; icon: "x"; onClicked: viewer.close() }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { text: viewer.info.name ?? ""; color: "white"; font.bold: true; elide: Text.ElideMiddle; Layout.fillWidth: true }
                    Text { text: viewer.info.taken ?? ""; color: "#a1a1aa"; font.pixelSize: 0.72 * viewer.em; elide: Text.ElideRight; Layout.fillWidth: true }
                }
                ActionButton { em: viewer.em; dark: true; icon: "heart"; onClicked: Library.toggleFavorite(viewer.pid)
                               Icon { visible: viewer.favorite; anchors.centerIn: parent; name: "heart"; filled: true; color: "#f43f5e"; size: 1.1 * viewer.em } }
                ActionButton { em: viewer.em; dark: true; icon: "rotate-cw"; onClicked: Library.turn(viewer.pid) }
                ActionButton { em: viewer.em; dark: true; icon: "plus"; onClicked: viewer.pickAlbum([viewer.pid]) }
                ActionButton { em: viewer.em; dark: true; icon: "info"; onClicked: viewer.details = !viewer.details }
                ActionButton {
                    em: viewer.em; dark: !viewer.deleteArmed; danger: viewer.deleteArmed; icon: "trash-2"; text: viewer.deleteArmed ? qsTr("Again") : ""
                    onClicked: {
                        if (!viewer.deleteArmed) { viewer.deleteArmed = true; return }
                        const pos = viewer.position
                        Library.trash([viewer.pid])
                        window.showToast(qsTr("Moved to the trash"))
                        const next = Library.idAt(Math.min(pos, Library.scopeCount - 1))
                        if (next >= 0) viewer.show(next, viewer.details && !viewer.wide); else viewer.close()
                    }
                }
            }

            Repeater {
                model: viewer.wide ? [-1, 1] : []
                Rectangle {
                    required property var modelData
                    visible: Library.idAt(viewer.position + modelData) >= 0
                    anchors.verticalCenter: parent.verticalCenter
                    x: modelData < 0 ? 0.72 * viewer.em : stage.width - width - 0.72 * viewer.em
                    width: 2.2 * viewer.em; height: width; radius: width / 2
                    color: arrow.pressed ? Qt.rgba(1, 1, 1, 0.35) : Qt.rgba(1, 1, 1, 0.2)
                    Icon { anchors.centerIn: parent; name: modelData < 0 ? "chevron-left" : "chevron-right"; color: "white"; size: 1.2 * viewer.em }
                    TapHandler { id: arrow; onTapped: viewer.step(modelData) }
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 0.72 * viewer.em
                text: viewer.position >= 0 ? qsTr("%1 of %2").arg(viewer.position + 1).arg(Library.scopeCount) : ""
                color: "#a1a1aa"
                font.pixelSize: 0.72 * viewer.em
            }
        }

        // Details beside the photo (wide).
        Rectangle {
            visible: viewer.wide && viewer.details
            Layout.fillHeight: true
            Layout.preferredWidth: 18 * viewer.em
            color: "#18181b"
            Flickable {
                anchors.fill: parent
                contentHeight: sideDetails.implicitHeight + 2 * viewer.em
                clip: true
                Details { id: sideDetails; x: viewer.em; y: viewer.em; width: parent.width - 2 * viewer.em }
            }
        }
    }

    // Details over the photo (phone), from the bottom.
    Rectangle {
        visible: !viewer.wide && viewer.details
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Math.min(parent.height * 0.6, sheetDetails.implicitHeight + 2 * viewer.em)
        radius: viewer.em
        color: "#18181b"
        Flickable {
            anchors.fill: parent
            contentHeight: sheetDetails.implicitHeight + 2 * viewer.em
            clip: true
            Details { id: sheetDetails; x: viewer.em; y: viewer.em; width: parent.width - 2 * viewer.em }
        }
    }

    component Details: ColumnLayout {
        spacing: 0.7 * viewer.em
        Text { text: qsTr("Details"); color: "white"; font.bold: true; font.pixelSize: 0.9 * viewer.em }
        Repeater {
            model: [[qsTr("Taken"), viewer.info.taken], [qsTr("Camera"), viewer.info.camera], [qsTr("Exposure"), viewer.info.exposure],
                    [qsTr("Size"), viewer.info.size], [qsTr("Place"), viewer.info.place], [qsTr("Albums"), viewer.info.albums],
                    [qsTr("File"), viewer.info.file]]
            ColumnLayout {
                required property var modelData
                visible: !!modelData[1]
                spacing: 0.1 * viewer.em
                Layout.fillWidth: true
                Text { text: modelData[0]; color: "#a1a1aa"; font.pixelSize: 0.72 * viewer.em }
                Text { text: modelData[1] ?? ""; color: "white"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 0.5 * viewer.em
            ActionButton { visible: !!viewer.info.place; em: viewer.em; dark: true; icon: "external-link"; text: qsTr("Map"); onClicked: Library.openMap(viewer.pid) }
            ActionButton { visible: Library.canReveal(); em: viewer.em; dark: true; icon: "folder-open"; text: qsTr("Show in folder"); onClicked: Library.reveal(viewer.pid) }
            ActionButton { em: viewer.em; dark: true; icon: "external-link"; text: qsTr("Open in another app"); onClicked: Library.openExternal(viewer.pid) }
        }
    }
}
