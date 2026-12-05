import QtQuick
import QtQuick.Controls

AppButton {
    id: root

    property bool copied: false

    variant: "ghost"
    iconName: copied ? "check" : "copy"
    text: copied ? "Copied" : ""
    Accessible.name: "Copy all"
    onClicked: {
        copied = true
        resetTimer.restart()
    }

    AppToolTip { visible: root.hovered && !root.copied; text: "Copy all" }
    Timer { id: resetTimer; interval: 1500; onTriggered: root.copied = false }
}
