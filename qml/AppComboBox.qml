import QtQuick
import QtQuick.Controls

ComboBox {
    id: root

    implicitHeight: 38
    leftPadding: 12
    rightPadding: 36
    Accessible.name: displayText
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Rectangle {
        radius: Theme.radius
        color: root.hovered || root.popup.visible ? Qt.tint(Theme.card, Theme.hover) : Theme.card
        border.width: root.visualFocus || root.popup.visible ? 2 : 1
        border.color: root.visualFocus || root.popup.visible ? Theme.accent : Theme.border
    }

    contentItem: Label {
        text: root.displayText
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: IconImage {
        x: root.width - width - 12
        anchors.verticalCenter: parent.verticalCenter
        name: "chevron-down"
        size: 16
        color: Theme.muted
        rotation: root.popup.visible ? 180 : 0
    }

    delegate: ItemDelegate {
        id: option

        required property var modelData
        required property int index

        width: ListView.view.width
        height: 34
        leftPadding: 10
        rightPadding: 10
        highlighted: root.highlightedIndex === index
        Accessible.name: modelData[root.textRole]
        HoverHandler { cursorShape: Qt.PointingHandCursor }

        background: Rectangle {
            radius: Theme.radius - 2
            color: option.highlighted ? Qt.alpha(Theme.accent, 0.14) : "transparent"
        }

        contentItem: Item {
            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: option.modelData[root.textRole]
                color: root.currentIndex === option.index ? Theme.accent : Theme.text
                font.bold: root.currentIndex === option.index
            }
            IconImage {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: root.currentIndex === option.index
                name: "check"
                size: 16
                color: Theme.accent
            }
        }
    }

    popup: Popup {
        y: root.height + 4
        width: root.width
        padding: 4
        implicitHeight: contentItem.implicitHeight + 2 * padding

        contentItem: ListView {
            implicitHeight: contentHeight
            clip: true
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            ScrollBar.vertical: AppScrollBar {}
        }

        background: Rectangle {
            radius: Theme.radius
            color: Theme.card
            border.width: 1
            border.color: Theme.border
        }
    }
}
