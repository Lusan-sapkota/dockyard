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
                { label: "All", states: [] },
                { label: "Running", states: ["running"] },
                { label: "Partial", states: ["partial"] },
                { label: "Stopped", states: ["stopped", "none"] }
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
                    Button { text: "Up"; highlighted: true; enabled: !composeModel.busy; onClicked: composeModel.up(filtered.sourceRow(index)) }
                    Button { text: "Down"; enabled: !composeModel.busy; onClicked: composeModel.down(filtered.sourceRow(index)) }
                    ToolButton {
                        visible: registered
                        text: "Remove"
                        enabled: !composeModel.busy
                        onClicked: composeModel.remove(filtered.sourceRow(index))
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
