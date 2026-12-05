import QtQuick
import QtQuick.Controls

ToolTip {
    id: root

    // Shows while the parent control is hovered, parent can be null while list rows are rebuilt.
    visible: parent !== null && parent.hovered === true
    delay: 400
    padding: 8

    contentItem: Label {
        text: root.text
        color: Theme.text
        font.pixelSize: Theme.captionSize
    }

    background: Rectangle {
        radius: Theme.radius
        color: Theme.card
        border.width: 1
        border.color: Theme.border
    }
}
