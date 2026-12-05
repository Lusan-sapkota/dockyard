import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Dockyard.Ui

Page {
    function stateColor(state) {
        if (state === "running") return Theme.running
        if (state === "paused" || state === "restarting") return Theme.warning
        return Theme.stopped
    }

    onVisibleChanged: if (visible) containerModel.refresh()

    FilterModel {
        id: filtered
        sourceModel: containerModel
        stateRole: "containerState"
        text: bar.text
        states: bar.states
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.spacing

        FilterBar {
            id: bar
            Layout.fillWidth: true
            placeholder: "Search containers by name, image or status"
            filters: [
                { label: "All", states: [] },
                { label: "Running", states: ["running"] },
                { label: "Stopped", states: ["exited", "created", "dead"] }
            ]
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: filtered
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
    }

    ColumnLayout {
        anchors.centerIn: parent
        visible: containerModel.error !== "" || list.count === 0
        spacing: Theme.spacing

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: containerModel.error !== "" ? "Docker is not reachable" : bar.active ? "No matches" : "No containers"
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
            visible: containerModel.error !== ""
            text: "Retry"
            onClicked: containerModel.refresh()
        }
    }
}
