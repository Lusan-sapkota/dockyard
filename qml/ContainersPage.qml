import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Dockyard.Ui

Page {
    background: Rectangle { color: Theme.page }

    function stateColor(state) {
        if (state === "running") return Theme.running
        if (state === "paused" || state === "restarting") return Theme.warning
        return Theme.stopped
    }

    function stateLabel(state) {
        return state.charAt(0).toUpperCase() + state.slice(1)
    }

    FilterModel {
        id: filtered
        sourceModel: containerModel
        stateRole: "containerState"
        text: bar.text
        states: bar.states
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing * 2
        spacing: Theme.spacing + 4

        PageHeader {
            Layout.fillWidth: true
            title: "Containers"
            subtitle: list.count + (list.count === 1 ? " container" : " containers")

            CleanupButton { kind: "containers"; visible: containerModel.error === "" }
        }

        FilterBar {
            id: bar
            Layout.fillWidth: true
            placeholder: "Search by name, image or status"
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
            spacing: 8
            clip: true

            delegate: Card {
                width: ListView.view.width
                height: 68
                clickable: true
                Accessible.name: name
                onClicked: inspector.open("container", itemId, name)

                RowLayout {
                    anchors.fill: parent
                    spacing: Theme.spacing

                    Item {
                        Layout.preferredWidth: 104
                        Layout.preferredHeight: 24
                        Badge { text: stateLabel(containerState); tone: stateColor(containerState) }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { Layout.fillWidth: true; text: name; font.bold: true; elide: Text.ElideRight }
                        Label { Layout.fillWidth: true; text: image; color: Theme.muted; font.pixelSize: Theme.captionSize; elide: Text.ElideRight }
                    }
                    Label {
                        Layout.preferredWidth: 200
                        text: status
                        color: Theme.muted
                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        visible: containerModel.error !== "" || list.count === 0
        iconName: containerModel.error !== "" ? "alert" : bar.active ? "search" : "containers"
        title: containerModel.error !== "" ? "Docker is not reachable" : bar.active ? "No matches" : "No containers"
        hint: containerModel.error !== "" ? containerModel.error : bar.active ? "Try a different search or filter." : "Containers you create will show up here."

        AppButton {
            visible: containerModel.error !== ""
            text: "Retry"
            iconName: "refresh"
            onClicked: containerModel.refresh()
        }
    }
}
