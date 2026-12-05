import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    readonly property bool dockerRunning: containerModel.error === ""
    readonly property var themes: [
        { label: "Follow system", value: "system" },
        { label: "Light", value: "light" },
        { label: "Dark", value: "dark" }
    ]

    background: Rectangle { color: Theme.page }

    ConfirmDialog {
        id: confirmDisable
        title: "Disable Docker?"
        message: "This stops the Docker service and keeps it from starting at boot. Running containers will be stopped. Images, volumes and data are kept."
        iconName: "stop"
        confirmText: "Disable Docker"
        tone: "danger"
        onConfirmed: daemonControl.disable()
    }

    component Section: Card {
        id: section

        property string heading
        property string hint
        default property alias body: bodyLayout.data

        Layout.fillWidth: true
        interactive: false

        ColumnLayout {
            id: bodyLayout
            width: parent.width
            spacing: 8

            Label { text: section.heading; font.bold: true; font.pixelSize: Theme.headingSize }
            Label {
                Layout.fillWidth: true
                visible: section.hint !== ""
                text: section.hint
                color: Theme.muted
                wrapMode: Text.WordWrap
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            x: Theme.spacing * 2
            y: Theme.spacing * 2
            width: Math.min(parent.width - 4 * Theme.spacing, 640)
            spacing: Theme.spacing + 4

            PageHeader { Layout.fillWidth: true; title: "Settings"; subtitle: "Preferences are saved automatically" }

            Section {
                heading: "Appearance"
                AppComboBox {
                    Layout.fillWidth: true
                    Accessible.name: "Appearance: " + displayText
                    model: themes
                    textRole: "label"
                    currentIndex: themes.findIndex(t => t.value === appSettings.theme)
                    onActivated: appSettings.theme = themes[currentIndex].value
                }
            }

            Section {
                heading: "System tray"
                AppSwitch {
                    text: "Show the tray icon"
                    checked: appSettings.trayEnabled
                    onToggled: appSettings.trayEnabled = checked
                }
            }

            Section {
                heading: "Compose projects"
                hint: "Projects from containers always appear. Use Add folder on the Compose page for projects outside your home."
                AppSwitch {
                    text: "Scan the home folder for compose files"
                    checked: appSettings.scanHome
                    onToggled: appSettings.scanHome = checked
                }
            }

            Section {
                heading: "Docker service"
                hint: "Changing the service asks for your password through the system prompt."

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing
                    Badge {
                        text: dockerRunning ? "Running" : "Not running"
                        tone: dockerRunning ? Theme.running : Theme.stopped
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        text: daemonControl.busy ? "Waiting for authorization..." : dockerRunning ? "Disable Docker" : "Enable Docker"
                        variant: dockerRunning ? "danger" : "primary"
                        enabled: !daemonControl.busy
                        onClicked: dockerRunning ? confirmDisable.open() : daemonControl.enable()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: daemonControl.message !== ""
                    text: daemonControl.message
                    color: Theme.stopped
                    wrapMode: Text.WordWrap
                }
                Label { text: "Socket: " + appSettings.socketPath; color: Theme.muted; font.pixelSize: Theme.captionSize }
            }

            Section {
                heading: "About"
                Label { text: "Dockyard " + Qt.application.version }
                Label { Layout.fillWidth: true; text: appDescription; color: Theme.muted; wrapMode: Text.WordWrap }
            }
        }
    }
}
