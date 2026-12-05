import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: root

    property string title
    property string message
    property string detail
    property string iconName: "alert"
    property string confirmText: "Confirm"
    property bool cancelVisible: true
    // primary or danger
    property string tone: "primary"

    readonly property color toneColor: tone === "danger" ? Theme.stopped : Theme.accent

    signal confirmed()

    function confirm() {
        close()
        confirmed()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(parent.width - 4 * Theme.spacing, 460)
    modal: true
    focus: true
    padding: Theme.spacing * 2
    closePolicy: Popup.CloseOnEscape
    onOpened: confirmButton.forceActiveFocus(Qt.TabFocusReason)

    Overlay.modal: Rectangle { color: Qt.alpha("black", 0.5) }

    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.card
        border.width: 1
        border.color: Theme.border
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing * 2
        Accessible.role: Accessible.Dialog
        Accessible.name: root.title

        Keys.onReturnPressed: cancelButton.activeFocus ? root.close() : root.confirm()
        Keys.onEnterPressed: cancelButton.activeFocus ? root.close() : root.confirm()

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing + 4

            Rectangle {
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                radius: 20
                color: Qt.alpha(root.toneColor, 0.16)

                IconImage { anchors.centerIn: parent; name: root.iconName; size: 20; color: root.toneColor }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Label { Layout.fillWidth: true; text: root.title; font.bold: true; font.pixelSize: Theme.headingSize; wrapMode: Text.WordWrap }
                Label { Layout.fillWidth: true; text: root.message; color: Theme.muted; wrapMode: Text.WordWrap }
                Label {
                    Layout.fillWidth: true
                    visible: root.detail !== ""
                    text: root.detail
                    color: Theme.muted
                    font.family: "monospace"
                    font.pixelSize: Theme.captionSize
                    elide: Text.ElideMiddle
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }
            AppButton { id: cancelButton; visible: root.cancelVisible; text: "Cancel"; onClicked: root.close() }
            AppButton {
                id: confirmButton
                text: root.confirmText
                variant: root.tone
                onClicked: root.confirm()
            }
        }
    }
}
