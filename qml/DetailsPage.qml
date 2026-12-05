import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    readonly property var tabs: inspector.kind === "container" ? ["Overview", "Logs", "Inspect"] : ["Overview", "Inspect"]
    readonly property string kindLabel: inspector.kind.charAt(0).toUpperCase() + inspector.kind.slice(1)

    background: Rectangle { color: Theme.page }

    onVisibleChanged: if (visible) tabBar.current = 0

    Shortcut {
        sequences: ["Escape", StandardKey.Back]
        enabled: root.visible && !logView.searching && !inspectView.searching
        onActivated: inspector.close()
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: root.visible && tabBar.current > 0
        onActivated: (root.tabs[tabBar.current] === "Logs" ? logView : inspectView).focusSearch()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing * 2
        spacing: Theme.spacing + 4

        PageHeader {
            Layout.fillWidth: true
            title: inspector.title
            subtitle: inspector.loading ? "Loading..." : kindLabel

            AppButton { text: "Refresh"; iconName: "refresh"; enabled: !inspector.loading; onClicked: inspector.refresh() }
            AppButton { text: "Back"; iconName: "arrow-left"; onClicked: inspector.close() }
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
            currentIndex: ["Overview", "Logs", "Inspect"].indexOf(root.tabs[tabBar.current])

            ScrollView {
                id: overview
                contentWidth: availableWidth
                ScrollBar.vertical: AppScrollBar {}

                Card {
                    width: overview.availableWidth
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
            }

            LineView { id: logView; lines: inspector.logLines; levels: true; follow: true; accessibleName: "container logs" }
            LineView { id: inspectView; lines: inspector.rawLines; accessibleName: "inspect data" }
        }
    }
}
