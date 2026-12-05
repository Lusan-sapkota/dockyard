import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string text
    property color tone: Theme.muted

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 24
    radius: height / 2
    color: Qt.alpha(tone, 0.16)

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 6

        Rectangle { Layout.preferredWidth: 6; Layout.preferredHeight: 6; radius: 3; color: root.tone }
        Label { text: root.text; color: root.tone; font.pixelSize: Theme.captionSize; font.bold: true }
    }
}
