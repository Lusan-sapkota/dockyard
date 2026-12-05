import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root

    property string iconName
    property string title
    property string hint
    default property alias extra: slot.data

    spacing: Theme.spacing

    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: 64
        Layout.preferredHeight: 64
        radius: 32
        color: Qt.alpha(Theme.accent, 0.12)

        IconImage {
            anchors.centerIn: parent
            name: root.iconName
            size: 28
            color: Theme.accent
        }
    }
    Label { Layout.alignment: Qt.AlignHCenter; text: root.title; font.pixelSize: Theme.headingSize + 2; font.bold: true }
    Label {
        Layout.alignment: Qt.AlignHCenter
        Layout.maximumWidth: 360
        visible: text !== ""
        text: root.hint
        color: Theme.muted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }
    RowLayout {
        id: slot
        Layout.alignment: Qt.AlignHCenter
        spacing: 8
    }
}
