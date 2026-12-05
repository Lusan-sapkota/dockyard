import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var sections: []
    property int currentIndex: 0
    property bool compact: false
    property bool dockerRunning: false

    color: Theme.sidebar
    implicitWidth: compact ? 68 : 220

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

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 6
            spacing: 8
            ToolTip.visible: root.compact && status.hovered
            ToolTip.text: root.dockerRunning ? "Docker is running" : "Docker is not running"

            Item { Layout.fillWidth: root.compact }
            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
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
