import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    function stateColor(state) {
        if (state === "running") return Theme.running
        if (state === "paused" || state === "restarting") return Theme.warning
        return Theme.stopped
    }

    onVisibleChanged: if (visible) containerModel.refresh()

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: Theme.spacing
        model: containerModel
        spacing: 4
        clip: true

        delegate: ItemDelegate {
            width: ListView.view.width
            contentItem: RowLayout {
                spacing: Theme.spacing
                Rectangle {
                    Layout.preferredWidth: 10
                    Layout.preferredHeight: 10
                    radius: 5
                    color: stateColor(containerState)
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Label { Layout.fillWidth: true; text: name; font.bold: true; elide: Text.ElideRight }
                    Label { Layout.fillWidth: true; text: image; color: Theme.muted; font.pixelSize: 12; elide: Text.ElideRight }
                }
                Label {
                    Layout.preferredWidth: 220
                    text: status
                    color: Theme.muted
                    elide: Text.ElideRight
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        visible: containerModel.error !== "" || list.count === 0
        spacing: Theme.spacing

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: containerModel.error !== "" ? "Docker is not reachable" : "No containers"
            font.pixelSize: 24
            font.bold: true
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            visible: containerModel.error !== ""
            text: containerModel.error
            color: Theme.muted
        }
        Button {
            Layout.alignment: Qt.AlignHCenter
            text: "Retry"
            onClicked: containerModel.refresh()
        }
    }
}
