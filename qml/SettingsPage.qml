import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    readonly property var themes: [
        { label: "Follow system", value: "system" },
        { label: "Light", value: "light" },
        { label: "Dark", value: "dark" }
    ]

    readonly property bool dockerRunning: containerModel.error === ""

    Dialog {
        id: confirmDisable
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.spacing, 480)
        modal: true
        title: "Disable Docker?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: daemonControl.disable()

        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: "This stops the Docker service and keeps it from starting at boot. Running containers will be stopped. Images, volumes and data are kept."
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.min(parent.width - 2 * Theme.spacing, 560)
            x: Theme.spacing
            spacing: Theme.spacing * 2

            ColumnLayout {
                Layout.topMargin: Theme.spacing
                spacing: 6
                Label { text: "Appearance"; font.bold: true; font.pixelSize: 16 }
                ComboBox {
                    Layout.fillWidth: true
                    model: themes
                    textRole: "label"
                    currentIndex: themes.findIndex(t => t.value === appSettings.theme)
                    onActivated: appSettings.theme = themes[currentIndex].value
                }
            }

            ColumnLayout {
                spacing: 6
                Label { text: "System tray"; font.bold: true; font.pixelSize: 16 }
                Switch {
                    text: "Show the tray icon"
                    checked: appSettings.trayEnabled
                    onToggled: appSettings.trayEnabled = checked
                }
            }

            ColumnLayout {
                spacing: 6
                Label { text: "Compose projects"; font.bold: true; font.pixelSize: 16 }
                Switch {
                    text: "Scan the home folder for compose files"
                    checked: appSettings.scanHome
                    onToggled: appSettings.scanHome = checked
                }
                Label {
                    Layout.fillWidth: true
                    text: "Projects from running and stopped containers always appear. Use Add folder for projects outside your home."
                    color: Theme.muted
                    wrapMode: Text.WordWrap
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Label { text: "Docker service"; font.bold: true; font.pixelSize: 16 }
                RowLayout {
                    spacing: Theme.spacing
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: dockerRunning ? Theme.running : Theme.stopped
                    }
                    Label { text: dockerRunning ? "Docker is running" : "Docker is not running" }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: daemonControl.busy ? "Waiting for authorization..." : dockerRunning ? "Disable Docker" : "Enable Docker"
                        enabled: !daemonControl.busy
                        onClicked: dockerRunning ? confirmDisable.open() : daemonControl.enable()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Changing the service asks for your password through the system prompt."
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

            ColumnLayout {
                spacing: 6
                Label { text: "Docker"; font.bold: true; font.pixelSize: 16 }
                Label { text: "Socket: " + appSettings.socketPath; color: Theme.muted }
                Label { text: "Set DOCKER_HOST to use another unix socket."; color: Theme.muted }
            }

            ColumnLayout {
                Layout.bottomMargin: Theme.spacing
                spacing: 6
                Label { text: "About"; font.bold: true; font.pixelSize: 16 }
                Label { text: "Dockyard " + Qt.application.version }
                Label { Layout.fillWidth: true; text: appDescription; color: Theme.muted; wrapMode: Text.WordWrap }
            }
        }
    }
}
