import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    property string title
    property string subtitle
    default property alias actions: actionRow.data

    spacing: Theme.spacing

    ColumnLayout {
        spacing: 2

        Label { text: root.title; font.pixelSize: Theme.titleSize; font.bold: true }
        Label { text: root.subtitle; color: Theme.muted; visible: text !== "" }
    }

    Item { Layout.fillWidth: true }

    RowLayout {
        id: actionRow
        Layout.fillWidth: false
        spacing: 8
    }
}
