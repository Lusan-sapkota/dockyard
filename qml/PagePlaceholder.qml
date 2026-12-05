import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    property string heading
    property string hint

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 6

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: heading
            font.pixelSize: 28
            font.bold: true
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: hint
            color: Theme.muted
        }
    }
}
