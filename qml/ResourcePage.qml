import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Dockyard.Ui

Page {
    property QtObject source
    property string heading
    property string noun: "items"
    property string iconName
    // container, image, volume or network, as the inspector expects.
    property string kind

    background: Rectangle { color: Theme.page }

    FilterModel {
        id: filtered
        sourceModel: source
        text: bar.text
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing * 2
        spacing: Theme.spacing + 4

        PageHeader {
            Layout.fillWidth: true
            title: heading
            subtitle: list.count + " " + (list.count === 1 ? noun.slice(0, -1) : noun)

            CleanupButton { kind: noun; visible: kind !== "networks" && source.error === "" }
        }

        FilterBar {
            id: bar
            Layout.fillWidth: true
            placeholder: "Search " + noun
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
                height: 64
                clickable: true
                Accessible.name: title
                onClicked: inspector.open(kind, itemId, title)

                RowLayout {
                    anchors.fill: parent
                    spacing: Theme.spacing

                    Rectangle {
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                        radius: Theme.radius
                        color: Qt.alpha(Theme.accent, 0.12)
                        IconImage { anchors.centerIn: parent; name: iconName; size: 18; color: Theme.accent }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { Layout.fillWidth: true; text: title; font.bold: true; elide: Text.ElideRight }
                        Label { Layout.fillWidth: true; text: subtitle; color: Theme.muted; font.pixelSize: Theme.captionSize; elide: Text.ElideMiddle }
                    }
                    Badge {
                        visible: composeProject !== ""
                        text: composeProject
                        tone: Theme.info
                        Accessible.name: "Compose project " + composeProject
                    }
                    Label {
                        Layout.preferredWidth: 150
                        text: detail
                        color: Theme.muted
                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        visible: source.error !== "" || list.count === 0
        iconName: source.error !== "" ? "alert" : bar.active ? "search" : iconName
        title: source.error !== "" ? "Docker is not reachable" : bar.active ? "No matches" : "No " + noun
        hint: source.error !== "" ? source.error : bar.active ? "Try a different search." : ""

        AppButton {
            visible: source.error !== ""
            text: "Retry"
            iconName: "refresh"
            onClicked: source.refresh()
        }
    }
}
