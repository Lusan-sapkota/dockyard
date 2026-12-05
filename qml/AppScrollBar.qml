import QtQuick
import QtQuick.Controls

ScrollBar {
    id: root

    padding: 2

    contentItem: Rectangle {
        implicitWidth: root.hovered || root.pressed ? 8 : 6
        implicitHeight: implicitWidth
        radius: width / 2
        color: Qt.alpha(Theme.text, root.pressed ? 0.5 : root.hovered ? 0.36 : 0.22)
        opacity: root.policy === ScrollBar.AlwaysOn || (root.active && root.size < 1) ? 1 : 0

        Behavior on opacity { NumberAnimation { duration: 160 } }
    }

    background: null
}
