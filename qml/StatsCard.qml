import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Card {
    id: root

    interactive: false

    component Meter: ColumnLayout {
        property string label
        property string value
        property var values
        property real maximum
        property color color

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 4

        Label { text: parent.label; color: Theme.muted }
        Label { text: parent.value; color: Theme.text; font.pixelSize: Theme.headingSize; font.weight: Font.DemiBold }
        Sparkline {
            Layout.fillWidth: true
            values: parent.values
            maximum: parent.maximum
            color: parent.color
            Accessible.ignored: true
        }
    }

    RowLayout {
        width: parent.width
        spacing: Theme.spacing * 2

        Meter {
            label: "CPU"
            value: statsFeed.cpu.toFixed(1) + " %"
            values: statsFeed.cpuHistory
            // A floor keeps idle noise from filling the whole chart.
            maximum: Math.max(5, ...statsFeed.cpuHistory) * 1.2
            color: Theme.accent
        }
        Meter {
            label: "Memory"
            value: statsFeed.memory
            values: statsFeed.memoryHistory
            maximum: Math.max(1, ...statsFeed.memoryHistory) * 1.2
            color: Theme.info
        }
    }
}
