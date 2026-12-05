import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ItemDelegate {
    id: root

    property bool selected: false
    property bool compact: false
    property string iconName

    implicitHeight: 40
    leftPadding: compact ? 0 : 12
    rightPadding: compact ? 0 : 12
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    AppToolTip { visible: root.compact && root.hovered; text: root.text }

    background: Rectangle {
        radius: Theme.radius
        color: root.selected ? Qt.alpha(Theme.accent, 0.16) : root.hovered ? Theme.hover : "transparent"
        Behavior on color { ColorAnimation { duration: 120 } }
    }

    contentItem: RowLayout {
        spacing: Theme.spacing

        Item { visible: root.compact; Layout.fillWidth: true }
        IconImage {
            name: root.iconName
            size: 20
            color: root.selected ? Theme.accent : Theme.muted
        }
        Label {
            visible: !root.compact
            Layout.fillWidth: true
            text: root.text
            font.bold: root.selected
            color: root.selected ? Theme.accent : Theme.text
            elide: Text.ElideRight
        }
        Item { visible: root.compact; Layout.fillWidth: true }
    }
}
