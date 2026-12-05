import QtQuick

ConfirmDialog {
    id: root

    property string action
    property int row

    function ask(kind, sourceRow, name, path) {
        action = kind
        row = sourceRow
        title = ({ up: "Start ", down: "Stop ", kill: "Kill " })[kind] + name + "?"
        detail = path
        kind === "kill" || appSettings.confirmCompose ? open() : confirmed()
    }

    message: ({
        up: "This runs docker compose up -d and starts every service of the project on this computer.",
        down: "This runs docker compose down. Containers and networks are removed, volumes and data are kept.",
        kill: "This runs docker compose kill. Every service stops right away without a clean shutdown."
    })[action] || ""
    iconName: ({ up: "play", down: "stop", kill: "alert" })[action] || "alert"
    confirmText: ({ up: "Start", down: "Stop", kill: "Kill" })[action] || "Confirm"
    tone: action === "up" ? "primary" : "danger"
    onConfirmed: {
        if (action === "up") composeModel.up(row)
        else if (action === "down") composeModel.down(row)
        else composeModel.action(row, action)
    }
}
