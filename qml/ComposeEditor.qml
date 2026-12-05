import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root

    property string loaded
    property bool editing: false
    // True while the shown save or check message still matches the text.
    property bool messageFresh: false
    readonly property string quickError: editing ? inspector.quickCheck(area.text) : ""
    readonly property bool dirty: area.text !== loaded
    readonly property bool searching: find.activeFocus
    readonly property bool hasFile: inspector.kind === "compose" && inspector.raw !== ""

    function load() {
        loaded = inspector.kind === "compose" ? inspector.raw : ""
        if (area.text !== loaded)
            area.text = loaded
    }

    function save() {
        if (dirty && hasFile && !inspector.saving && quickError === "") {
            messageFresh = true
            inspector.saveComposeFile(area.text)
        }
    }

    function check() {
        messageFresh = true
        inspector.checkComposeFile(area.text)
    }

    function setEditing(on) {
        editing = on
        if (on)
            area.forceActiveFocus()
    }

    function focusSearch() {
        find.forceActiveFocus()
        find.selectAll()
    }

    function findNext() {
        const text = area.text.toLowerCase(), query = find.text.toLowerCase()
        if (query === "") return
        let at = text.indexOf(query, area.selectionEnd)
        if (at < 0) at = text.indexOf(query)
        if (at >= 0) area.select(at, at + query.length)
    }

    spacing: 8
    Component.onCompleted: load()

    Connections {
        target: inspector
        function onChanged() {
            if (!root.dirty || inspector.raw === area.text || inspector.kind !== "compose")
                root.load()
        }
    }

    Shortcut {
        sequences: [StandardKey.Save]
        enabled: root.visible && root.editing
        onActivated: root.save()
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        SearchInput {
            id: find
            Layout.fillWidth: true
            placeholderText: "Find in file, Enter for next"
            Accessible.name: "Find in compose file"
            Keys.onReturnPressed: root.findNext()
            Keys.onEnterPressed: root.findNext()
            Keys.onEscapePressed: text !== "" ? clear() : area.forceActiveFocus()
        }
        RowLayout {
            visible: root.editing
            spacing: 8

            AppButton { iconName: "undo"; variant: "ghost"; enabled: area.canUndo; Accessible.name: "Undo"; onClicked: area.undo()
                AppToolTip { text: "Undo" } }
            AppButton { iconName: "redo"; variant: "ghost"; enabled: area.canRedo; Accessible.name: "Redo"; onClicked: area.redo()
                AppToolTip { text: "Redo" } }
            AppButton { text: "Check"; iconName: "check"; enabled: root.hasFile && !inspector.saving && root.quickError === ""; onClicked: root.check()
                AppToolTip { text: "Validate with docker compose without saving" } }
            AppButton { text: "Revert"; enabled: root.dirty && !inspector.saving; onClicked: { inspector.refresh(); root.load() } }
            AppButton {
                text: inspector.saving ? "Saving..." : "Save"
                variant: "primary"
                enabled: root.dirty && root.hasFile && !inspector.saving && root.quickError === ""
                onClicked: root.save()
            }
        }
    }

    Label {
        readonly property bool showSaveMessage: inspector.saveMessage !== "" && (root.messageFresh || !root.dirty)

        Layout.fillWidth: true
        visible: text !== ""
        text: !root.hasFile ? "This project has no compose file in its folder."
            : root.quickError !== "" ? root.quickError
            : showSaveMessage ? inspector.saveMessage
            : root.dirty ? "Unsaved changes. Save checks the file with docker compose first."
            : ""
        color: !root.hasFile || root.quickError !== "" || (showSaveMessage && inspector.saveFailed) ? Theme.stopped
             : showSaveMessage ? Theme.running : Theme.warning
        wrapMode: Text.WordWrap
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Theme.radiusLarge
        color: Theme.card
        border.width: area.activeFocus ? 2 : 1
        border.color: area.activeFocus ? Theme.accent : Theme.border

        ScrollView {
            anchors.fill: parent
            anchors.margins: 4
            ScrollBar.vertical: AppScrollBar {}

            TextArea {
                id: area
                readOnly: !root.hasFile || !root.editing
                selectByMouse: true
                persistentSelection: true
                color: Theme.text
                selectionColor: Qt.alpha(Theme.accent, 0.35)
                selectedTextColor: Theme.text
                padding: Theme.spacing
                font.family: "monospace"
                font.pixelSize: Theme.captionSize + 1
                wrapMode: TextEdit.NoWrap
                background: null
                Accessible.name: "Compose file"
                onTextChanged: root.messageFresh = false
                // YAML forbids tabs, so Tab inserts two spaces.
                Keys.onTabPressed: insert(cursorPosition, "  ")

                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: editMenu.popup()
                }

                Menu {
                    id: editMenu
                    MenuItem { text: "Undo"; enabled: area.canUndo; onTriggered: area.undo() }
                    MenuItem { text: "Redo"; enabled: area.canRedo; onTriggered: area.redo() }
                    MenuSeparator {}
                    MenuItem { text: "Cut"; enabled: area.selectedText !== "" && !area.readOnly; onTriggered: area.cut() }
                    MenuItem { text: "Copy"; enabled: area.selectedText !== ""; onTriggered: area.copy() }
                    MenuItem { text: "Paste"; enabled: area.canPaste; onTriggered: area.paste() }
                    MenuSeparator {}
                    MenuItem { text: "Select all"; onTriggered: area.selectAll() }
                }
            }
        }

        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 4

            AppButton {
                variant: "ghost"
                iconName: "edit"
                visible: root.hasFile
                checked: root.editing
                enabled: !(root.editing && root.dirty)
                Accessible.name: root.editing ? "Stop editing" : "Edit file"
                onClicked: root.setEditing(!root.editing)
                AppToolTip { text: !parent.enabled ? "Save or revert first" : root.editing ? "Stop editing" : "Edit file" }
            }
            CopyButton {
                visible: area.text !== ""
                onClicked: inspector.copyText(area.text)
            }
        }
    }
}
