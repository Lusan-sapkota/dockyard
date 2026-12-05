import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Dockyard.Ui

Page {
    function stateColor(state) {
        if (state === "running") return Theme.running
        if (state === "partial") return Theme.warning
        if (state === "stopped") return Theme.stopped
        if (state === "hidden") return Theme.muted
        return Theme.muted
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

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacing
            anchors.rightMargin: Theme.spacing
            Label { Layout.fillWidth: true; text: "Compose projects"; font.bold: true; font.pixelSize: 16 }
            Label { visible: composeModel.scanning; text: "Scanning for projects..."; color: Theme.muted }
            Button { text: "Rescan"; enabled: !composeModel.scanning; onClicked: composeModel.rescan() }
            Button { text: "Add folder"; onClicked: picker.open() }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.spacing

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
                        color: stateColor(projectState)
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label { Layout.fillWidth: true; text: name; font.bold: true; elide: Text.ElideRight }
                        Label { Layout.fillWidth: true; text: path; color: Theme.muted; font.pixelSize: 12; elide: Text.ElideMiddle }
                    }
                    Label { text: summary; color: Theme.muted }
                    Button {
                        visible: !hidden
                        text: "Up"
                        highlighted: true
                        enabled: !composeModel.busy
                        onClicked: confirm.ask("up", filtered.sourceRow(index), name, path)
                    }
                    Button {
                        visible: !hidden
                        text: "Down"
                        enabled: !composeModel.busy
                        onClicked: confirm.ask("down", filtered.sourceRow(index), name, path)
                    }
                    ToolButton {
                        visible: registered && !hidden
                        text: "Remove"
                        enabled: !composeModel.busy
                        onClicked: composeModel.remove(filtered.sourceRow(index))
                    }
                    ToolButton {
                        text: hidden ? "Unhide" : "Hide"
                        onClicked: composeModel.setHidden(filtered.sourceRow(index), !hidden)
                    }
                }
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: 160
            visible: composeModel.output !== ""

            TextArea {
                readOnly: true
                text: composeModel.output
                font.family: "monospace"
                wrapMode: Text.WrapAnywhere
                onTextChanged: cursorPosition = length
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        visible: list.count === 0
        spacing: Theme.spacing

        Label { Layout.alignment: Qt.AlignHCenter; text: bar.active ? "No matches" : "No compose projects"; font.pixelSize: 24; font.bold: true }
        Label { Layout.alignment: Qt.AlignHCenter; visible: !bar.active; text: composeModel.scanning ? "Looking through your home folder..." : "Add a folder that has a compose file."; color: Theme.muted }
    }
}
