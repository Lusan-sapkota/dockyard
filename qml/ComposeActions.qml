import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root

    // Bumped on every model rebuild so the project lookup below runs again.
    property int revision: 0
    readonly property var project: revision >= 0 ? composeModel.projectAt(inspector.itemId) : ({})
    readonly property string projectState: project.state || ""
    readonly property bool live: !project.hidden && (projectState === "running" || projectState === "partial")
    readonly property bool ready: !composeModel.busy && project.row >= 0

    spacing: Theme.spacing

    Connections {
        target: composeModel
        function onModelReset() { root.revision++ }
        function onBusyChanged() {
            if (!composeModel.busy) {
                composeModel.refresh()
                inspector.refresh()
            }
        }
    }

    ComposeConfirm { id: confirm }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        AppButton {
            visible: !root.project.hidden && root.projectState !== "running"
            text: "Up"
            iconName: "play"
            variant: "primary"
            enabled: root.ready
            onClicked: confirm.ask("up", root.project.row, inspector.title, inspector.itemId)
        }
        AppButton { visible: root.live; text: "Restart"; iconName: "refresh"; enabled: root.ready; onClicked: composeModel.action(root.project.row, "restart") }
        AppButton { visible: root.live; text: "Stop"; iconName: "stop"; enabled: root.ready
            onClicked: composeModel.action(root.project.row, "stop")
            AppToolTip { text: "Stop the containers and keep them" } }
        AppButton { visible: root.live; text: "Kill"; iconName: "alert"; variant: "danger"; enabled: root.ready
            onClicked: confirm.ask("kill", root.project.row, inspector.title, inspector.itemId) }
        AppButton {
            visible: !root.project.hidden && root.projectState !== "none"
            text: "Down"
            iconName: "power"
            enabled: root.ready
            onClicked: confirm.ask("down", root.project.row, inspector.title, inspector.itemId)
            AppToolTip { text: "Remove the containers and networks, volumes are kept" }
        }
        AppButton {
            text: root.project.hidden ? "Unhide" : "Hide"
            iconName: root.project.hidden ? "eye" : "eye-off"
            enabled: root.project.row >= 0
            onClicked: composeModel.setHidden(root.project.row, !root.project.hidden)
        }
        Label { visible: composeModel.busy; text: "Running docker compose..."; color: Theme.muted }
        Item { Layout.fillWidth: true }
    }

    Label {
        Layout.fillWidth: true
        visible: composeModel.message !== ""
        text: composeModel.message
        color: Theme.stopped
        wrapMode: Text.WordWrap
    }
}
