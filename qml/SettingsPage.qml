import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property var sections: []

    readonly property bool dockerRunning: containerModel.error === ""
    readonly property var themes: [
        { label: "Follow system", value: "system" },
        { label: "Light", value: "light" },
        { label: "Dark", value: "dark" }
    ]
    readonly property var logSizes: [
        { label: "Last 500 lines", value: 500 },
        { label: "Last 1000 lines", value: 1000 },
        { label: "Last 5000 lines", value: 5000 }
    ]
    readonly property var pageNames: sections.slice(0, -1).map(s => ({ label: s.name, value: s.name }))

    background: Rectangle { color: Theme.page }

    Toast { id: toast }

    // Results of a check need no action, so they show as a toast instead of staying in the page.
    readonly property string updateState: updater.state
    onUpdateStateChanged: {
        if (updateState === "current" || updateState === "failed")
            toast.show(updater.message, updateState === "failed")
    }

    ConfirmDialog {
        id: confirmDisable
        title: "Disable Docker?"
        message: "This stops the Docker service and keeps it from starting at boot. Running containers will be stopped. Images, volumes and data are kept."
        iconName: "stop"
        confirmText: "Disable Docker"
        tone: "danger"
        onConfirmed: daemonControl.disable()
    }

    component Choice: AppComboBox {
        property string setting
        Layout.preferredWidth: 200
        textRole: "label"
        currentIndex: model.findIndex(o => o.value === appSettings[setting])
        onActivated: appSettings[setting] = model[currentIndex].value
    }

    component Toggle: AppSwitch {
        property string setting
        checked: appSettings[setting]
        onToggled: appSettings[setting] = checked
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            x: Theme.spacing * 2
            y: Theme.spacing * 2
            width: scroll.availableWidth - 4 * Theme.spacing
            spacing: Theme.spacing + 4

            PageHeader { Layout.fillWidth: true; title: "Settings"; subtitle: "Preferences are saved automatically" }

            GridLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: Theme.spacing * 2
                columns: width >= 900 ? 2 : 1
                columnSpacing: Theme.spacing + 4
                rowSpacing: Theme.spacing + 4

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "Appearance"
                    iconName: "contrast"

                    SettingRow {
                        title: "Theme"
                        hint: "Follow system matches your desktop."
                        Choice { model: root.themes; setting: "theme"; Accessible.name: "Theme" }
                    }
                    SettingRow {
                        title: "Start page"
                        hint: "The page shown when Dockyard opens."
                        Choice { model: root.pageNames; setting: "startPage"; Accessible.name: "Start page" }
                    }
                }

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "Window and tray"
                    iconName: "window"

                    SettingRow {
                        title: "Show the tray icon"
                        hint: "Open or quit Dockyard from the system tray."
                        Toggle { setting: "trayEnabled"; Accessible.name: "Show the tray icon" }
                    }
                    SettingRow {
                        title: "Close to tray"
                        hint: "When on, closing the window keeps Dockyard running in the tray. When off, closing the window quits Dockyard."
                        Toggle { setting: "closeToTray"; enabled: appSettings.trayEnabled; Accessible.name: "Close to tray" }
                    }
                    SettingRow {
                        title: "Notifications"
                        hint: "Tell you when a container exits with an error or a compose command finishes. Shown through the tray icon."
                        Toggle { setting: "notifications"; enabled: appSettings.trayEnabled; Accessible.name: "Notifications" }
                    }
                }

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "Compose projects"
                    iconName: "compose"

                    SettingRow {
                        title: "Scan the home folder"
                        hint: "Finds compose files in your home. Projects from containers always appear."
                        Toggle { setting: "scanHome"; Accessible.name: "Scan the home folder" }
                    }
                    SettingRow {
                        title: "Confirm Up and Down"
                        hint: "Ask before starting or stopping a project."
                        Toggle { setting: "confirmCompose"; Accessible.name: "Confirm Up and Down" }
                    }
                }

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "Logs"
                    iconName: "lines"

                    SettingRow {
                        title: "Lines to load"
                        hint: "How much history the Logs tab fetches. More lines take longer to load."
                        Choice { model: root.logSizes; setting: "logLines"; Accessible.name: "Lines to load" }
                    }
                }

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "Docker service"
                    iconName: "power"

                    SettingRow {
                        visible: appSettings.dockerContext === "default"
                        title: "Service"
                        hint: "Changing it asks for your password through the system prompt."
                        Badge {
                            text: dockerRunning ? "Running" : "Not running"
                            tone: dockerRunning ? Theme.running : Theme.stopped
                        }
                        AppButton {
                            text: daemonControl.busy ? "Waiting..." : dockerRunning ? "Disable" : "Enable"
                            variant: dockerRunning ? "danger" : "primary"
                            enabled: !daemonControl.busy
                            Accessible.name: dockerRunning ? "Disable Docker" : "Enable Docker"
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
                    SettingRow {
                        title: "Context"
                        hint: "Contexts with a unix socket, from ~/.docker. Socket: " + appSettings.socketPath
                        Choice { model: appSettings.contextChoices; setting: "dockerContext"; Accessible.name: "Docker context" }
                    }
                }

                SettingsSection {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    heading: "About"
                    iconName: "info"

                    SettingRow {
                        title: "Dockyard " + Qt.application.version
                        hint: appDescription

                        AppButton {
                            visible: ["idle", "current", "failed", "checking"].includes(updater.state)
                            text: updater.state === "checking" ? "Checking..." : "Check for updates"
                            iconName: "refresh"
                            enabled: updater.state !== "checking"
                            onClicked: updater.check()
                        }
                        AppButton {
                            visible: updater.state === "available"
                            text: updater.canInstall ? "Update to " + updater.latest : "Open release page"
                            variant: "primary"
                            onClicked: updater.canInstall ? updater.install() : updater.openPage()
                        }
                        AppButton {
                            visible: ["downloading", "installing"].includes(updater.state)
                            enabled: false
                            text: updater.state === "installing" ? "Installing..." : "Downloading " + updater.progress + "%"
                        }
                        AppButton {
                            visible: updater.state === "ready"
                            text: "Restart to update"
                            variant: "primary"
                            onClicked: updater.restart()
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== "" && updater.state !== "current" && updater.state !== "failed"
                        text: updater.state === "available" && updater.message === "" ? "Dockyard " + updater.latest + " is available."
                            : updater.state === "ready" ? "Dockyard " + updater.latest + " is installed. Restart to start using it."
                            : updater.message
                        color: Theme.muted
                        font.pixelSize: Theme.captionSize
                        wrapMode: Text.WordWrap
                    }
                    SettingRow {
                        title: "Settings file"
                        hint: appSettings.filePath
                    }
                }
            }
        }
    }
}
