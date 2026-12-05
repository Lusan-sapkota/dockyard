import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property string placeholder: "Search"
    // Each filter is { label, states }, an empty states list means all.
    property var filters: []
    property int current: 0

    readonly property string text: field.text
    readonly property var states: filters.length > 0 ? filters[current].states : []
    readonly property bool active: text !== "" || current > 0

    spacing: Theme.spacing

    SearchInput {
        id: field
        Layout.fillWidth: true
        placeholderText: root.placeholder
    }

    Rectangle {
        visible: root.filters.length > 0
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
                model: root.filters
                delegate: AbstractButton {
                    text: modelData.label
                    checkable: true
                    autoExclusive: true
                    checked: index === root.current
                    implicitHeight: 30
                    implicitWidth: label.implicitWidth + 24
                    onClicked: root.current = index

                    background: Rectangle {
                        radius: Theme.radius
                        color: checked ? Qt.alpha(Theme.accent, 0.18) : parent.hovered ? Theme.hover : "transparent"
                    }
                    contentItem: Label {
                        id: label
                        text: parent.text
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        color: checked ? Theme.accent : Theme.muted
                        font.bold: checked
                    }
                }
            }
        }
    }
}
