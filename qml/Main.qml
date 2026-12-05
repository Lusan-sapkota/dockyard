import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform

ApplicationWindow {
    id: window

    readonly property var sections: [
        { name: "Containers", hint: "Running and stopped containers" },
        { name: "Compose", hint: "Projects from any folder" },
        { name: "Images", hint: "Local images" },
        { name: "Volumes", hint: "Named volumes" },
        { name: "Networks", hint: "Docker networks" },
        { name: "Settings", hint: "Theme, tray and notifications" }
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
            sections: window.sections.map(s => s.name)
            compact: window.width < 720
            currentIndex: pages.currentIndex
            onCurrentIndexChanged: pages.currentIndex = currentIndex
        }

        StackLayout {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                model: window.sections
                delegate: PagePlaceholder {
                    heading: modelData.name
                    hint: modelData.hint
                }
            }
        }
    }
}
