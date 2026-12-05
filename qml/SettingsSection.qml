import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Card {
    id: root

    property string heading
    property string iconName
    default property alias rows: rowLayout.data

    interactive: false

    ColumnLayout {
        id: rowLayout
        width: parent.width
        spacing: Theme.spacing

        RowLayout {
            spacing: 10
            Rectangle {
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
                radius: Theme.radius
                color: Qt.alpha(Theme.accent, 0.12)
                IconImage { anchors.centerIn: parent; name: root.iconName; size: 16; color: Theme.accent }
            }
            Label { text: root.heading; font.bold: true; font.pixelSize: Theme.headingSize }
            Item { Layout.fillWidth: true }
        }
    }
}
