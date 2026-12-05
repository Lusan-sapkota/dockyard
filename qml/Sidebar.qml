import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var sections: []
    property int currentIndex: 0
    property bool compact: false
    property bool collapsible: true
    property bool dockerRunning: false

    color: Theme.sidebar
    implicitWidth: compact ? 68 : 220
    Behavior on implicitWidth { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: 4

        Repeater {
            model: root.sections
            delegate: SidebarItem {
                Layout.fillWidth: true
                text: modelData.name
                iconName: modelData.icon
                compact: root.compact
                selected: index === root.currentIndex
                onClicked: root.currentIndex = index
            }
        }

        Item { Layout.fillHeight: true }

        SidebarItem {
            Layout.fillWidth: true
            text: root.compact ? "Expand sidebar" : "Collapse sidebar"
            iconName: "sidebar"
            compact: root.compact
            visible: root.collapsible
            Accessible.name: text
            onClicked: appSettings.sidebarCollapsed = !appSettings.sidebarCollapsed
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 6
            spacing: 8

            AppToolTip { visible: root.compact && status.hovered; text: root.dockerRunning ? "Docker is running" : "Docker is not running" }

            Item { Layout.fillWidth: root.compact }
            IconImage {
                name: "docker"
                size: 16
                color: root.dockerRunning ? Theme.running : Theme.stopped
            }
            Label {
                visible: !root.compact
                Layout.fillWidth: true
                text: root.dockerRunning ? "Docker is running" : "Docker is not running"
                color: Theme.muted
                font.pixelSize: Theme.captionSize
            }
            Item { Layout.fillWidth: root.compact }

            HoverHandler { id: status }
        }
    }
}
