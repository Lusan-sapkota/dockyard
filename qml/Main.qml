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

    AppMenuBar {
        window: window
        sections: window.sections
        onNavigate: index => sidebar.currentIndex = index
        onBack: details.requestClose()
        onAddFolder: { sidebar.currentIndex = 1; composePage.pickFolder() }
        onRefresh: inspector.active ? inspector.refresh()
                                    : [containerModel, composeModel, imageModel, volumeModel, networkModel][pages.currentIndex]?.refresh()
    }

    function showWindow() {
        window.show()
        window.raise()
        window.requestActivate()
    }

    Component.onCompleted: sidebar.currentIndex = Math.max(0, sections.findIndex(s => s.name === appSettings.startPage))
    onClosing: close => {
        if (appSettings.trayEnabled && appSettings.closeToTray) {
            close.accepted = false
            window.hide()
        }
    }

    Platform.SystemTrayIcon {
        visible: appSettings.trayEnabled
        icon.source: "qrc:/qt/qml/Dockyard/dockyard.svg"
        tooltip: appDescription
        onActivated: reason => { if (reason === Platform.SystemTrayIcon.Trigger) window.showWindow() }

        menu: Platform.Menu {
            Platform.MenuItem { text: "Show Dockyard"; onTriggered: window.showWindow() }
            Platform.MenuItem { text: "Quit"; onTriggered: Qt.quit() }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Clicking empty space clears focus, so text fields drop their focus ring.
        TapHandler { onTapped: window.contentItem.forceActiveFocus() }

        Sidebar {
            id: sidebar
            Layout.fillHeight: true
            sections: window.sections
            dockerRunning: containerModel.error === ""
            compact: window.width < 720
            currentIndex: pages.currentIndex
            onCurrentIndexChanged: { pages.currentIndex = currentIndex; if (inspector.active) details.requestClose() }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            DaemonBanner {
                Layout.fillWidth: true
                visible: containerModel.error !== ""
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                StackLayout {
                    id: pages
                    anchors.fill: parent
                    visible: !inspector.active

                    ContainersPage {}
                    ComposePage { id: composePage }
                    ResourcePage { source: imageModel; heading: "Images"; kind: "image"; noun: "images"; iconName: "images" }
                    ResourcePage { source: volumeModel; heading: "Volumes"; kind: "volume"; noun: "volumes"; iconName: "volumes" }
                    ResourcePage { source: networkModel; heading: "Networks"; kind: "network"; noun: "networks"; iconName: "networks" }
                    SettingsPage { sections: window.sections }
                }

                DetailsPage { id: details; anchors.fill: parent; visible: inspector.active }
            }
        }
    }
}
