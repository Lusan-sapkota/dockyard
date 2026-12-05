import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ItemDelegate {
    id: root

    property bool selected: false
    property bool compact: false
    property string iconName

    implicitHeight: 40
    ToolTip.visible: compact && hovered
    ToolTip.text: text

    background: Rectangle {
        radius: Theme.radius
        color: root.selected ? Qt.alpha(Theme.accent, 0.18) : root.hovered ? Qt.alpha(Theme.accent, 0.08) : "transparent"
    }

    contentItem: RowLayout {
        spacing: Theme.spacing

        Rectangle {
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            Layout.leftMargin: compact ? 6 : 0
            radius: 6
            color: root.selected ? Theme.accent : Theme.muted

            Image {
                anchors.centerIn: parent
                source: "icons/" + root.iconName + ".svg"
                sourceSize.width: 32
                sourceSize.height: 32
                width: 16
                height: 16
            }
        }
        Label {
            visible: !root.compact
            Layout.fillWidth: true
            text: root.text
            font.bold: root.selected
            elide: Text.ElideRight
        }
    }
}
