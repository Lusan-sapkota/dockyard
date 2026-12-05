import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform

ApplicationWindow {
    visible: true
    width: 960
    height: 600
    minimumWidth: 480
    minimumHeight: 320
    title: "Dockyard"

    Platform.SystemTrayIcon {
        visible: true
        icon.source: "qrc:/qt/qml/Dockyard/dockyard.svg"
        tooltip: appDescription
    }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 8

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "Dockyard"
            font.pixelSize: 32
            font.bold: true
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: appDescription
            opacity: 0.7
        }
    }
}
