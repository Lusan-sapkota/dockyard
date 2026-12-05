import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A short message at the bottom of the window that goes away by itself.
Popup {
    id: root

    property string text
    property string tone: "info"

    function show(message, error) {
        text = message
        tone = error ? "error" : "info"
        hide.interval = error ? 6000 : 3000
        hide.restart()
        open()
    }

    parent: Overlay.overlay
    x: Math.round((parent.width - width) / 2)
    y: parent.height - height - Theme.spacing * 3
    width: Math.min(implicitWidth, parent.width - Theme.spacing * 4)
    padding: Theme.spacing
    leftPadding: Theme.spacing + 4
    rightPadding: Theme.spacing + 4
    closePolicy: Popup.CloseOnEscape
    focus: false

    Timer { id: hide; onTriggered: root.close() }

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 200 } }

    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.card
        border.width: 1
        border.color: root.tone === "error" ? Qt.alpha(Theme.stopped, 0.6) : Theme.border
    }

    contentItem: RowLayout {
        spacing: 8

        IconImage {
            name: root.tone === "error" ? "alert" : "check"
            size: 16
            color: root.tone === "error" ? Theme.stopped : Theme.running
        }
        Label {
            Layout.fillWidth: true
            text: root.text
            color: Theme.text
            wrapMode: Text.WordWrap
            Accessible.role: Accessible.AlertMessage
        }
    }
}
