import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root

    readonly property string status: (inspector.facts.find(f => f.label === "Status") || {}).value || ""
    readonly property bool live: status === "running" || status === "paused" || status === "restarting"

    function ask(action) {
        confirm.action = action
        confirm.open()
    }

    spacing: 8

    ConfirmDialog {
        id: confirm

        property string action

        title: (action === "kill" ? "Kill " : "Remove ") + inspector.title + "?"
        message: action === "kill"
            ? "This stops the container right away without a clean shutdown. Unsaved work inside it may be lost."
            : root.live ? "The container is running. It will be stopped and removed. Named volumes are kept."
                        : "The container is removed. Its image and named volumes are kept."
        iconName: action === "kill" ? "alert" : "trash"
        confirmText: action === "kill" ? "Kill" : "Remove"
        tone: "danger"
        onConfirmed: inspector.act(action)
    }

    AppButton { visible: !root.live; text: "Start"; iconName: "play"; variant: "primary"; enabled: !inspector.acting; onClicked: inspector.act("start") }
    AppButton { visible: root.status === "paused"; text: "Resume"; iconName: "play"; variant: "primary"; enabled: !inspector.acting; onClicked: inspector.act("unpause") }
    AppButton { visible: root.live; text: "Stop"; iconName: "stop"; enabled: !inspector.acting; onClicked: inspector.act("stop") }
    AppButton { visible: root.status === "running"; text: "Restart"; iconName: "refresh"; enabled: !inspector.acting; onClicked: inspector.act("restart") }
    AppButton { visible: root.status === "running"; text: "Pause"; iconName: "pause"; enabled: !inspector.acting; onClicked: inspector.act("pause") }
    AppButton { visible: root.live; text: "Kill"; iconName: "alert"; variant: "danger"; enabled: !inspector.acting; onClicked: root.ask("kill") }
    AppButton { text: "Remove"; iconName: "trash"; variant: "danger"; enabled: !inspector.acting; onClicked: root.ask("remove") }
    Label { visible: inspector.acting; text: "Working..."; color: Theme.muted }
    Item { Layout.fillWidth: true }
    AppButton { visible: root.status === "running"; text: "Open terminal"; iconName: "terminal"; onClicked: inspector.openTerminal() }
}
