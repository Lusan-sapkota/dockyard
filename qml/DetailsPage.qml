import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    readonly property var tabs: inspector.kind === "container" ? ["Overview", "Logs", "Inspect"]
                              : inspector.kind === "compose" ? ["Overview", "Logs", "File"] : ["Overview", "Inspect"]
    readonly property string kindLabel: inspector.kind === "compose" ? "Compose project"
                                      : inspector.kind.charAt(0).toUpperCase() + inspector.kind.slice(1)
    readonly property string currentTab: tabs[tabBar.current]

    // Closes the page, asking first when the compose file has unsaved edits.
    function requestClose() {
        if (editor.dirty)
            discard.open()
        else
            inspector.close()
    }

    background: Rectangle { color: Theme.page }

    Binding {
        target: statsFeed
        property: "watching"
        value: root.visible && root.currentTab === "Overview" && root.Window.visibility !== Window.Hidden && root.Window.visibility !== Window.Minimized
    }

    onVisibleChanged: if (visible) {
        tabBar.current = 0
        editor.editing = false
    }

    ConfirmDialog {
        id: discard
        title: "Discard your changes?"
        message: "The compose file has edits that are not saved."
        confirmText: "Discard"
        tone: "danger"
        onConfirmed: {
            editor.load()
            inspector.close()
        }
    }

    Shortcut {
        sequences: ["Escape", StandardKey.Back]
        enabled: root.visible && !logView.searching && !inspectView.searching && !editor.searching && !discard.opened
        onActivated: root.requestClose()
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: root.visible && tabBar.current > 0
        onActivated: ({ Logs: logView, Inspect: inspectView, File: editor })[root.currentTab].focusSearch()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing * 2
        spacing: Theme.spacing + 4

        PageHeader {
            Layout.fillWidth: true
            title: inspector.title
            subtitle: inspector.loading ? "Loading..." : kindLabel

            AppButton { text: "Refresh"; iconName: "refresh"; enabled: !inspector.loading && !editor.dirty; onClicked: inspector.refresh() }
            AppButton { text: "Back"; iconName: "arrow-left"; onClicked: root.requestClose() }
        }

        SegmentedControl {
            id: tabBar
            options: root.tabs
        }

        Label {
            Layout.fillWidth: true
            visible: inspector.error !== ""
            text: inspector.error
            color: Theme.stopped
            wrapMode: Text.WordWrap
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: ["Overview", "Logs", "Inspect", "File"].indexOf(root.currentTab)

            ScrollView {
                id: overview
                contentWidth: availableWidth
                ScrollBar.vertical: AppScrollBar {}

                ColumnLayout {
                    width: overview.availableWidth
                    spacing: Theme.spacing

                    ComposeActions { Layout.fillWidth: true; visible: inspector.kind === "compose" }
                    ContainerActions { id: containerActions; Layout.fillWidth: true; visible: inspector.kind === "container" && inspector.facts.length > 0 }
                    AppButton {
                        readonly property string composeName: (inspector.facts.find(f => f.label === "Compose project") || {}).value || ""
                        readonly property var project: composeName !== "" ? composeModel.projectNamed(composeName) : ({})
                        visible: inspector.kind === "volume" && project.path !== undefined
                        text: "Open " + project.name
                        iconName: "compose"
                        onClicked: inspector.open("compose", project.path, project.name)
                    }
                    StatsCard { Layout.fillWidth: true; visible: statsFeed.ready && (inspector.kind === "compose" || containerActions.status === "running") }

                    Card {
                        Layout.fillWidth: true
                        interactive: false

                        ColumnLayout {
                            width: parent.width
                            spacing: Theme.spacing

                            Repeater {
                                model: inspector.facts
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing * 2

                                    Label {
                                        Layout.preferredWidth: 140
                                        Layout.alignment: Qt.AlignTop
                                        text: modelData.label
                                        color: Theme.muted
                                    }
                                    TextEdit {
                                        Layout.fillWidth: true
                                        text: modelData.value
                                        readOnly: true
                                        selectByMouse: true
                                        wrapMode: Text.WrapAnywhere
                                        color: Theme.text
                                        selectionColor: Qt.alpha(Theme.accent, 0.35)
                                        Accessible.name: modelData.label + ": " + modelData.value
                                    }
                                }
                            }
                        }
                    }

                    OutputView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        visible: inspector.kind === "compose" && composeModel.output !== ""
                        text: composeModel.output
                        accessibleName: "Compose output"
                    }
                }
            }

            LineView {
                id: logView
                feed: logFeed
                levels: true
                follow: true
                accessibleName: "container logs"

                AppComboBox {
                    readonly property var seconds: [0, 3600, 600]
                    model: ["All lines", "Last hour", "Last 10 minutes"]
                    currentIndex: Math.max(0, seconds.indexOf(logFeed.since))
                    Accessible.name: "Show logs since"
                    onActivated: index => logFeed.since = seconds[index]
                }
                AppSwitch {
                    text: "Follow"
                    checked: logFeed.following
                    onToggled: logFeed.following = checked
                }
            }
            LineView { id: inspectView; lines: inspector.rawLines; accessibleName: "inspect data" }
            ComposeEditor { id: editor }
        }
    }
}
