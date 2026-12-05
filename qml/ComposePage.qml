import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Dockyard.Ui

Page {
    background: Rectangle { color: Theme.page }

    function stateColor(state) {
        if (state === "running") return Theme.running
        if (state === "partial") return Theme.warning
        if (state === "stopped") return Theme.stopped
        return Theme.muted
    }

    function stateLabel(state) {
        return { running: "Running", partial: "Partial", stopped: "Stopped", none: "Not started", hidden: "Hidden" }[state]
    }

    onVisibleChanged: if (visible) composeModel.refresh()

    FilterModel {
        id: filtered
        sourceModel: composeModel
        stateRole: "projectState"
        text: bar.text
        states: bar.states
    }

    Dialog {
        id: confirm

        property string action
        property int row
        property string project
        property string folder

        function ask(kind, sourceRow, name, path) {
            action = kind
            row = sourceRow
            project = name
            folder = path
            open()
        }

        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.spacing, 480)
        modal: true
        title: action === "up" ? "Start " + project + "?" : "Stop " + project + "?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: action === "up" ? composeModel.up(row) : composeModel.down(row)

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.spacing
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: confirm.action === "up"
                    ? "This runs docker compose up -d and starts every service of the project on this computer."
                    : "This runs docker compose down. Containers and networks are removed, volumes and data are kept."
            }
            Label { Layout.fillWidth: true; text: confirm.folder; color: Theme.muted; elide: Text.ElideMiddle }
        }
    }

    FolderDialog {
        id: picker
        title: "Choose a project folder"
        onAccepted: composeModel.addFolder(selectedFolder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing * 2
        spacing: Theme.spacing + 4

        PageHeader {
            Layout.fillWidth: true
            title: "Compose"
            subtitle: composeModel.scanning ? "Scanning your home folder..." : list.count + (list.count === 1 ? " project" : " projects")

            AppButton { text: "Rescan"; iconName: "refresh"; enabled: !composeModel.scanning; onClicked: composeModel.rescan() }
            AppButton { text: "Add folder"; iconName: "folder-plus"; variant: "primary"; onClicked: picker.open() }
        }

        Label {
            Layout.fillWidth: true
            visible: composeModel.message !== ""
            text: composeModel.message
            color: Theme.stopped
            wrapMode: Text.WordWrap
        }

        FilterBar {
            id: bar
            Layout.fillWidth: true
            placeholder: "Search projects by name or folder"
            filters: [
                { label: "All", states: ["running", "partial", "stopped", "none"] },
                { label: "Running", states: ["running"] },
                { label: "Partial", states: ["partial"] },
                { label: "Stopped", states: ["stopped", "none"] },
                { label: "Hidden", states: ["hidden"] }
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
                height: 72

                RowLayout {
                    anchors.fill: parent
                    spacing: Theme.spacing

                    Item {
                        Layout.preferredWidth: 104
                        Layout.preferredHeight: 24
                        Badge { text: stateLabel(projectState); tone: stateColor(projectState) }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { Layout.fillWidth: true; text: name; font.bold: true; elide: Text.ElideRight }
                        Label { Layout.fillWidth: true; text: path; color: Theme.muted; font.pixelSize: Theme.captionSize; elide: Text.ElideMiddle }
                    }
                    Label { visible: projectState === "running" || projectState === "partial"; text: summary; color: Theme.muted }
                    AppButton {
                        visible: !hidden && projectState !== "running"
                        text: "Up"
                        iconName: "play"
                        variant: "primary"
                        enabled: !composeModel.busy
                        onClicked: confirm.ask("up", filtered.sourceRow(index), name, path)
                    }
                    AppButton {
                        visible: !hidden && projectState !== "none"
                        text: "Down"
                        iconName: "stop"
                        enabled: !composeModel.busy
                        onClicked: confirm.ask("down", filtered.sourceRow(index), name, path)
                    }
                    AppButton {
                        visible: registered && !hidden
                        variant: "ghost"
                        iconName: "trash"
                        enabled: !composeModel.busy
                        Accessible.name: "Remove project"
                        ToolTip.visible: hovered
                        ToolTip.text: "Remove from the list"
                        onClicked: composeModel.remove(filtered.sourceRow(index))
                    }
                    AppButton {
                        variant: "ghost"
                        iconName: hidden ? "eye" : "eye-off"
                        text: hidden ? "Unhide" : ""
                        Accessible.name: hidden ? "Unhide project" : "Hide project"
                        ToolTip.visible: hovered
                        ToolTip.text: hidden ? "Show this project again" : "Hide this project"
                        onClicked: composeModel.setHidden(filtered.sourceRow(index), !hidden)
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 160
            visible: composeModel.output !== ""
            radius: Theme.radiusLarge
            color: Theme.card
            border.width: 1
            border.color: Theme.border

            ScrollView {
                anchors.fill: parent
                anchors.margins: 4

                TextArea {
                    readOnly: true
                    text: composeModel.output
                    font.family: "monospace"
                    wrapMode: Text.WrapAnywhere
                    background: null
                    onTextChanged: cursorPosition = length
                }
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        visible: list.count === 0
        iconName: bar.active ? "search" : "compose"
        title: bar.active ? "No matches" : composeModel.scanning ? "Looking for projects" : "No compose projects"
        hint: bar.active ? "Try a different search or filter." : "Projects are found from your containers and your home folder. Use Add folder for anywhere else."
    }
}
