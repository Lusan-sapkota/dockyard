import QtQuick
import QtQuick.Controls

Switch {
    id: root

    spacing: 12
    Accessible.name: text

    indicator: Rectangle {
        x: root.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 40
        implicitHeight: 22
        radius: height / 2
        color: root.checked ? (root.hovered ? Qt.lighter(Theme.accent, 1.12) : Theme.accent)
                            : Qt.alpha(Theme.text, root.hovered ? 0.28 : 0.2)

        Rectangle {
            x: root.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            radius: 8
            color: "white"

            Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: height / 2
            color: "transparent"
            border.width: 2
            border.color: Theme.accent
            visible: root.visualFocus
        }
    }

    contentItem: Label {
        leftPadding: root.indicator.width + root.spacing
        text: root.text
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
    }
}
