import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property string title
    property string hint
    default property alias control: controlSlot.data

    Layout.fillWidth: true
    spacing: Theme.spacing * 2

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2

        Label { Layout.fillWidth: true; text: root.title; wrapMode: Text.WordWrap }
        Label {
            Layout.fillWidth: true
            visible: root.hint !== ""
            text: root.hint
            color: Theme.muted
            font.pixelSize: Theme.captionSize
            wrapMode: Text.WordWrap
        }
    }

    RowLayout {
        id: controlSlot
        Layout.fillWidth: false
        spacing: 8
    }
}
