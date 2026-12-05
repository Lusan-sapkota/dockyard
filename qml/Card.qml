import QtQuick

Rectangle {
    id: root

    default property alias content: inner.data
    property bool interactive: true
    property int padding: Theme.spacing + 2

    implicitHeight: inner.childrenRect.height + 2 * padding
    radius: Theme.radiusLarge
    color: interactive && hover.hovered ? Qt.tint(Theme.card, Theme.hover) : Theme.card
    border.width: 1
    border.color: Theme.border

    Behavior on color { ColorAnimation { duration: 120 } }
    HoverHandler { id: hover }

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: root.padding
    }
}
