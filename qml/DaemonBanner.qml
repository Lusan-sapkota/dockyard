import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    implicitHeight: row.implicitHeight + 2 * Theme.spacing
    color: Qt.alpha(Theme.warning, 0.16)

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.alpha(Theme.warning, 0.5)
    }

    TapHandler {
        enabled: !daemonControl.busy
        onTapped: daemonControl.enable()
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing * 2
        anchors.rightMargin: Theme.spacing * 2
        spacing: Theme.spacing

        IconImage { name: "alert"; size: 22; color: Theme.warning }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Label { text: "Docker is disabled on your system"; font.bold: true }
            Label {
                Layout.fillWidth: true
                text: "Click here to enable it, then your containers will show up."
                color: Theme.muted
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: daemonControl.message !== ""
                text: daemonControl.message
                color: Theme.stopped
                wrapMode: Text.WordWrap
            }
        }
        AppButton {
            variant: "primary"
            text: daemonControl.busy ? "Waiting for authorization..." : "Enable Docker"
            enabled: !daemonControl.busy
            onClicked: daemonControl.enable()
        }
    }
}
