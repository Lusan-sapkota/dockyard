import QtQuick

Rectangle {
    id: root

    default property alias content: inner.data
    property bool interactive: true
    property int padding: Theme.spacing + 2
    property bool clickable: false

    signal clicked()

    implicitHeight: inner.childrenRect.height + 2 * padding
    radius: Theme.radiusLarge
    color: interactive && hover.hovered ? Qt.tint(Theme.card, Theme.hover) : Theme.card
    border.width: 1
    border.color: Theme.border

    Behavior on color { ColorAnimation { duration: 120 } }
    activeFocusOnTab: clickable
    Accessible.role: clickable ? Accessible.Button : Accessible.Pane
    Accessible.onPressAction: clicked()
    Keys.onReturnPressed: if (clickable) clicked()
    Keys.onEnterPressed: if (clickable) clicked()
    Keys.onSpacePressed: if (clickable) clicked()

    HoverHandler { id: hover; cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor }
    TapHandler { enabled: root.clickable; onTapped: root.clicked() }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: root.radius + 3
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
        visible: root.clickable && root.activeFocus
    }

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: root.padding
    }
}
