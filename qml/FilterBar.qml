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
    readonly property bool active: text !== "" || states.length > 0

    spacing: Theme.spacing

    TextField {
        id: field
        Layout.fillWidth: true
        placeholderText: root.placeholder
        selectByMouse: true
    }

    Button {
        visible: field.text !== ""
        text: "Clear"
        flat: true
        onClicked: field.clear()
    }

    Repeater {
        model: root.filters
        delegate: Button {
            text: modelData.label
            checkable: true
            autoExclusive: true
            checked: index === root.current
            highlighted: checked
            onClicked: root.current = index
        }
    }
}
