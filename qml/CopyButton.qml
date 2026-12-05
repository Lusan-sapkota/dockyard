import QtQuick
import QtQuick.Controls

AppButton {
    id: root

    property bool copied: false
    property string label: "Copy all"

    variant: "ghost"
    iconName: copied ? "check" : "copy"
    text: copied ? "Copied" : ""
    Accessible.name: label
    onClicked: {
        copied = true
        resetTimer.restart()
    }

    AppToolTip { visible: root.hovered && !root.copied; text: root.label }
    Timer { id: resetTimer; interval: 1500; onTriggered: root.copied = false }
}
