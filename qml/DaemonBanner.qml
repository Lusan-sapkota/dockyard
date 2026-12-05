import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AbstractButton {
    id: root

    enabled: !daemonControl.busy
    implicitHeight: content.implicitHeight + 2 * Theme.spacing
    onClicked: daemonControl.enable()

    background: Rectangle {
        color: Qt.alpha(Theme.warning, root.hovered ? 0.28 : 0.2)
    }

    contentItem: ColumnLayout {
        id: content
        spacing: 2

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font.bold: true
            text: daemonControl.busy ? "Waiting for authorization..." : "Docker is disabled on your system. Click here to enable it."
        }
        Label {
            Layout.fillWidth: true
            visible: daemonControl.message !== ""
            horizontalAlignment: Text.AlignHCenter
            text: daemonControl.message
            color: Theme.stopped
            wrapMode: Text.WordWrap
        }
    }
}
