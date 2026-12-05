import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform

ApplicationWindow {
    id: window

    readonly property var sections: [
        { name: "Containers", icon: "containers", hint: "Running and stopped containers" },
        { name: "Compose", icon: "compose", hint: "Projects from any folder" },
        { name: "Images", icon: "images", hint: "Local images" },
        { name: "Volumes", icon: "volumes", hint: "Named volumes" },
        { name: "Networks", icon: "networks", hint: "Docker networks" },
        { name: "Settings", icon: "settings", hint: "Theme, tray and notifications" }
    ]

    visible: true
    width: 1024
    height: 640
    minimumWidth: 560
    minimumHeight: 400
    title: "Dockyard"
    color: Theme.page
    palette.window: Theme.page
    palette.windowText: Theme.text
    palette.base: Theme.card
    palette.alternateBase: Theme.sidebar
    palette.text: Theme.text
    palette.button: Theme.card
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: "white"
    palette.placeholderText: Theme.muted
    palette.toolTipBase: Theme.card
    palette.toolTipText: Theme.text

    Platform.SystemTrayIcon {
        visible: appSettings.trayEnabled
        icon.source: "qrc:/qt/qml/Dockyard/dockyard.svg"
        tooltip: appDescription
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.fillHeight: true
            sections: window.sections
            dockerRunning: containerModel.error === ""
            compact: window.width < 720
            currentIndex: pages.currentIndex
            onCurrentIndexChanged: pages.currentIndex = currentIndex
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            DaemonBanner {
                Layout.fillWidth: true
                visible: containerModel.error !== ""
            }

            StackLayout {
                id: pages
                Layout.fillWidth: true
                Layout.fillHeight: true

                ContainersPage {}
                ComposePage {}
                ResourcePage { source: imageModel; heading: "Images"; noun: "images"; iconName: "images" }
                ResourcePage { source: volumeModel; heading: "Volumes"; noun: "volumes"; iconName: "volumes" }
                ResourcePage { source: networkModel; heading: "Networks"; noun: "networks"; iconName: "networks" }
                SettingsPage {}
            }
        }
    }
}
