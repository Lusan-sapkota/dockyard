import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var sections: []
    property int currentIndex: 0
    property bool compact: false

    color: Theme.sidebar
    implicitWidth: compact ? 64 : 208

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
    }
}
