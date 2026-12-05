import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var options: []
    property int current: 0

    implicitWidth: segments.implicitWidth + 8
    implicitHeight: 38
    radius: Theme.radiusLarge
    color: Theme.card
    border.width: 1
    border.color: Theme.border

    RowLayout {
        id: segments
        anchors.centerIn: parent
        spacing: 2

        Repeater {
            model: root.options
            delegate: AbstractButton {
                id: segment

                required property string modelData
                required property int index

                text: modelData
                checkable: true
                autoExclusive: true
                checked: index === root.current
                implicitHeight: 30
                implicitWidth: label.implicitWidth + 24
                Accessible.name: text
                onClicked: root.current = index
                HoverHandler { cursorShape: Qt.PointingHandCursor }

                background: Rectangle {
                    radius: Theme.radius
                    color: segment.checked ? Qt.alpha(Theme.accent, 0.18) : segment.hovered ? Theme.hover : "transparent"
                    border.width: segment.visualFocus ? 2 : 0
                    border.color: Theme.accent
                }
                contentItem: Label {
                    id: label
                    text: segment.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: segment.checked ? Theme.accent : Theme.muted
                    font.bold: segment.checked
                }
            }
        }
    }
}
