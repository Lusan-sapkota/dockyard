import QtQuick
import QtQuick.Controls

TextField {
    id: root

    implicitHeight: 38
    leftPadding: 38
    rightPadding: 38
    selectByMouse: true
    color: Theme.text
    placeholderTextColor: Theme.muted

    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.card
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? Theme.accent : Theme.border
    }

    IconImage {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        name: "search"
        size: 16
        color: Theme.muted
    }

    AbstractButton {
        visible: root.text !== ""
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 26
        height: 26
        Accessible.name: "Clear search"
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        onClicked: root.clear()

        background: Rectangle { radius: 13; color: parent.hovered ? Theme.hover : "transparent" }
        contentItem: Item {
            IconImage {
                anchors.centerIn: parent
                name: "close"
                size: 14
                color: Theme.muted
            }
        }
    }
}
