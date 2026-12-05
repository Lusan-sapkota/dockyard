import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property alias text: area.text
    property string accessibleName
    // Keeps the view scrolled to the newest line.
    property bool follow: true

    radius: Theme.radiusLarge
    color: Theme.card
    border.width: 1
    border.color: Theme.border

    ScrollView {
        anchors.fill: parent
        anchors.margins: 4
        ScrollBar.vertical: AppScrollBar {}

        TextArea {
            id: area
            readOnly: true
            selectByMouse: true
            color: Theme.text
            selectionColor: Qt.alpha(Theme.accent, 0.35)
            selectedTextColor: Theme.text
            padding: Theme.spacing
            rightPadding: Theme.spacing + 44
            font.family: "monospace"
            font.pixelSize: Theme.captionSize
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            background: null
            Accessible.name: root.accessibleName
            onTextChanged: cursorPosition = root.follow ? length : 0
        }
    }

    CopyButton {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        visible: area.text !== ""
        onClicked: {
            const position = area.cursorPosition
            area.selectAll()
            area.copy()
            area.deselect()
            area.cursorPosition = position
        }
    }
}
