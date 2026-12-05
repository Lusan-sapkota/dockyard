import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    property QtObject source
    property string emptyText

    onVisibleChanged: if (visible) source.refresh()

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: Theme.spacing
        model: source
        spacing: 4
        clip: true

        delegate: ItemDelegate {
            width: ListView.view.width
            contentItem: RowLayout {
                spacing: Theme.spacing
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Label { Layout.fillWidth: true; text: title; font.bold: true; elide: Text.ElideRight }
                    Label { Layout.fillWidth: true; text: subtitle; color: Theme.muted; font.pixelSize: 12; elide: Text.ElideMiddle }
                }
                Label {
                    Layout.preferredWidth: 160
                    text: detail
                    color: Theme.muted
                    elide: Text.ElideRight
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        visible: source.error !== "" || list.count === 0
        spacing: Theme.spacing

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: source.error !== "" ? "Docker is not reachable" : emptyText
            font.pixelSize: 24
            font.bold: true
        }
        Button {
            Layout.alignment: Qt.AlignHCenter
            text: "Retry"
            onClicked: source.refresh()
        }
    }
}
