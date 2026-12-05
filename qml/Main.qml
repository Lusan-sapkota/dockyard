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

    Platform.SystemTrayIcon {
        visible: true
        icon.source: "qrc:/qt/qml/Dockyard/dockyard.svg"
        tooltip: appDescription
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.fillHeight: true
            sections: window.sections
            compact: window.width < 720
            currentIndex: pages.currentIndex
            onCurrentIndexChanged: pages.currentIndex = currentIndex
        }

        StackLayout {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true

            ContainersPage {}

            Repeater {
                model: window.sections.slice(1)
                delegate: PagePlaceholder {
                    heading: modelData.name
                    hint: modelData.hint
                }
            }
        }
    }
}
