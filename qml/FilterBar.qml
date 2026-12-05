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

    SegmentedControl {
        visible: root.filters.length > 0
        options: root.filters.map(f => f.label)
        current: root.current
        onCurrentChanged: root.current = current
    }
}
