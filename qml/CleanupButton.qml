import QtQuick
import QtQuick.Controls

// Previews what the prune API would remove, asks, then runs it.
AppButton {
    id: root

    // images, containers or volumes
    property string kind

    readonly property var words: ({
        images: { noun: "untagged images", what: "Images without a tag that no container uses." },
        containers: { noun: "stopped containers", what: "Containers that are not running, with any changes made inside them." },
        volumes: { noun: "unused volumes", what: "The data in these volumes is deleted for good and cannot be recovered. Only anonymous volumes that no container uses are removed, named volumes are kept." }
    })[kind]

    text: cleaner.busy ? "Checking..." : "Clean up"
    iconName: "trash"
    enabled: !cleaner.busy
    onClicked: cleaner.preview(kind)

    function inform(title, message) {
        dialog.title = title
        dialog.message = message
        dialog.detail = ""
        dialog.tone = "primary"
        dialog.iconName = "info"
        dialog.confirmText = "OK"
        dialog.cancelVisible = false
        dialog.ask = false
        dialog.open()
    }

    Connections {
        target: cleaner
        function onPreviewed(kind, count, size, names) {
            if (kind !== root.kind)
                return
            if (count === 0)
                return root.inform("Nothing to clean up", "There are no " + root.words.noun + ".")
            dialog.title = (kind === "volumes" ? "Delete " : "Remove ") + count + " " + root.words.noun + "?"
            dialog.message = root.words.what + " This frees about " + size + "."
            dialog.detail = names
            dialog.tone = "danger"
            dialog.iconName = "trash"
            dialog.confirmText = kind === "volumes" ? "Delete data" : "Remove"
            dialog.cancelVisible = true
            dialog.ask = true
            dialog.open()
        }
        function onPruned(kind, freed) { if (kind === root.kind) root.inform("Cleaned up", "Freed " + freed + ".") }
        function onFailed(message) { if (root.visible) root.inform("Could not clean up", message) }
    }

    ConfirmDialog {
        id: dialog
        property bool ask: false
        onConfirmed: if (ask) cleaner.prune(root.kind)
    }
}
