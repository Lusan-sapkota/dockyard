import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property var lines: []

    signal copyRequested()

    function lineColor(line) {
        if (/\b(ERR|ERROR|FATAL|CRIT|CRITICAL|PANIC)\b/i.test(line)) return Theme.stopped
        if (/\b(WRN|WARN|WARNING)\b/i.test(line)) return Theme.warning
        return Theme.text
    }

    radius: Theme.radiusLarge
    color: Theme.card
    border.width: 1
    border.color: Theme.border

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: 4
        clip: true
        reuseItems: true
        model: root.lines
        Accessible.name: "Container logs"
        ScrollBar.vertical: AppScrollBar {}
        onCountChanged: positionViewAtEnd()

        delegate: Label {
            required property string modelData
            required property int index

            width: ListView.view.width
            text: modelData
            color: root.lineColor(modelData)
            font.family: "monospace"
            font.pixelSize: Theme.captionSize
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            textFormat: Text.PlainText
            topPadding: 4
            bottomPadding: 4
            leftPadding: Theme.spacing
            rightPadding: Theme.spacing + 44
            background: Rectangle { color: index % 2 ? Qt.alpha(Theme.text, 0.035) : "transparent" }
        }
    }

    CopyButton {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        visible: list.count > 0
        onClicked: root.copyRequested()
    }
}
