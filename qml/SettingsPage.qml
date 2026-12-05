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

    Dialog {
        id: confirmDisable
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.spacing, 480)
        modal: true
        title: "Disable Docker?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: daemonControl.disable()

        contentItem: Label {
            wrapMode: Text.WordWrap
            text: "This stops the Docker service and keeps it from starting at boot. Running containers will be stopped. Images, volumes and data are kept."
        }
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

        ColumnLayout {
            x: Theme.spacing * 2
            y: Theme.spacing * 2
            width: Math.min(parent.width - 4 * Theme.spacing, 640)
            spacing: Theme.spacing + 4

            PageHeader { Layout.fillWidth: true; title: "Settings"; subtitle: "Preferences are saved automatically" }

            Section {
                heading: "Appearance"
                ComboBox {
                    Layout.fillWidth: true
                    model: themes
                    textRole: "label"
                    currentIndex: themes.findIndex(t => t.value === appSettings.theme)
                    onActivated: appSettings.theme = themes[currentIndex].value
                }
            }

            Section {
                heading: "System tray"
                Switch {
                    text: "Show the tray icon"
                    checked: appSettings.trayEnabled
                    onToggled: appSettings.trayEnabled = checked
                }
            }

            Section {
                heading: "Compose projects"
                hint: "Projects from containers always appear. Use Add folder on the Compose page for projects outside your home."
                Switch {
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
