// The broker (or the demo home), and the dashboard as a file.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import IotDashboard

Flickable {
    id: page
    required property real em
    contentHeight: col.implicitHeight + 2 * em
    clip: true
    property string note: ""
    readonly property var b: Hub.broker

    component Field: RowLayout {
        property alias label: l.text
        Layout.fillWidth: true
        Text { id: l; color: "#94a3b8"; Layout.preferredWidth: 7 * page.em }
    }

    ColumnLayout {
        id: col
        x: page.em; y: page.em
        width: Math.min(page.width - 2 * page.em, 40 * page.em)
        spacing: 0.6 * page.em
        Text { text: qsTr("Settings"); color: "white"; font.pixelSize: page.em * 1.5; font.bold: true }
        RowLayout {
            Switch { id: demo; checked: page.b.demo }
            Text { text: qsTr("Use the demo home (no broker)"); color: "#e2e8f0"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        }
        Text { text: qsTr("Broker"); color: "white"; font.bold: true; Layout.topMargin: 0.5 * page.em }
        Field { label: qsTr("Host"); TextField { id: host; Layout.fillWidth: true; text: page.b.host; placeholderText: "test.mosquitto.org, mqtts://host"; inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase } }
        Field { label: qsTr("Port"); TextField { id: port; Layout.fillWidth: true; text: page.b.port; inputMethodHints: Qt.ImhDigitsOnly }
                CheckBox { id: tls; text: "TLS"; checked: page.b.tls; onToggled: port.text = checked ? "8883" : "1883" } }
        Field { label: qsTr("User name"); TextField { id: user; Layout.fillWidth: true; text: page.b.user; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
        Field { label: qsTr("Password"); TextField { id: password; Layout.fillWidth: true; text: page.b.password; echoMode: TextInput.Password } }
        Field { label: qsTr("Client id"); TextField { id: clientId; Layout.fillWidth: true; text: page.b.clientId; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
        Field { label: qsTr("Topics"); TextField { id: topics; Layout.fillWidth: true; text: page.b.topics; placeholderText: "home/#, sensors/+/state"; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText } }
        Field { label: qsTr("CA file"); Text { text: page.b.caFile || qsTr("the system's"); color: "#e2e8f0"; elide: Text.ElideMiddle; Layout.fillWidth: true }
                Button { text: qsTr("Choose…"); onClicked: caDialog.open() } }
        Button {
            text: qsTr("Connect"); highlighted: true
            onClicked: Hub.setBroker({ demo: demo.checked, host: host.text.trim(), port: parseInt(port.text) || 1883, tls: tls.checked, user: user.text,
                                      password: password.text, clientId: clientId.text.trim(), topics: topics.text.trim() })
        }
        Text { text: Hub.status; color: Hub.online ? "#86efac" : "#fcd34d"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        Text { text: qsTr("To try a real broker: test.mosquitto.org, port 1883, or 8886 with TLS."); color: "#64748b"; wrapMode: Text.Wrap; Layout.fillWidth: true }

        Text { text: qsTr("The dashboard"); color: "white"; font.bold: true; Layout.topMargin: page.em }
        RowLayout {
            Button { text: qsTr("Save to a file…"); onClicked: saveDialog.open() }
            Button { text: qsTr("Open a file…"); onClicked: openDialog.open() }
        }
        Text { visible: page.note !== ""; text: page.note; color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true }
    }
    FileDialog { id: saveDialog; fileMode: FileDialog.SaveFile; defaultSuffix: "json"; nameFilters: [qsTr("Dashboards (*.json)")]
                 onAccepted: { const e = Hub.saveDashboard(selectedFile); page.note = e || qsTr("Saved (without the password).") } }
    FileDialog { id: openDialog; nameFilters: [qsTr("Dashboards (*.json)"), qsTr("All files (*)")]
                 onAccepted: { const e = Hub.openDashboard(selectedFile); page.note = e || qsTr("Opened.") } }
    FileDialog { id: caDialog; nameFilters: [qsTr("Certificates (*.crt *.pem)"), qsTr("All files (*)")]
                 onAccepted: Hub.setBroker({ caFile: selectedFile.toString().replace("file://", "") }) }
}
