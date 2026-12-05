import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root

    // primary, secondary, ghost or danger
    property string variant: "secondary"
    property string iconName

    readonly property bool filled: variant === "primary"
    readonly property color tone: variant === "danger" ? Theme.stopped : Theme.accent
    readonly property color foreground: filled ? "white" : variant === "danger" ? Theme.stopped : Theme.text

    implicitHeight: 34
    implicitWidth: text === "" ? implicitHeight : implicitContentWidth + leftPadding + rightPadding
    leftPadding: text === "" ? 0 : 12
    rightPadding: text === "" ? 0 : 12
    opacity: enabled ? 1 : 0.45
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Rectangle {
        radius: Theme.radius
        color: root.filled ? (root.down ? Qt.darker(Theme.accent, 1.25) : root.hovered ? Qt.lighter(Theme.accent, 1.12) : Theme.accent)
                           : root.down || root.checked ? Qt.alpha(root.tone, 0.22) : root.hovered ? Qt.alpha(root.tone, 0.12) : "transparent"
        border.width: root.filled || root.variant === "ghost" ? 0 : 1
        border.color: root.variant === "danger" ? Qt.alpha(Theme.stopped, 0.5) : Theme.border

        Behavior on color { ColorAnimation { duration: 120 } }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: Theme.radius + 3
            color: "transparent"
            border.width: 2
            border.color: Theme.accent
            visible: root.visualFocus
        }
    }

    contentItem: RowLayout {
        spacing: 6

        Item { Layout.fillWidth: true }
        IconImage {
            visible: root.iconName !== ""
            name: root.iconName
            size: 16
            color: root.foreground
        }
        Label {
            visible: root.text !== ""
            text: root.text
            color: root.foreground
            font.bold: root.filled
        }
        Item { Layout.fillWidth: true }
    }
}
