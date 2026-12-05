import QtQuick
import Qt.labs.platform

// Native menu bar, shown in the KDE global menu where the platform supports it.
MenuBar {
    id: root

    property var sections: []

    signal navigate(int index)
    signal addFolder()
    signal refresh()
    signal back()

    Menu {
        title: "&File"

        MenuItem { text: "&Add Compose Folder..."; shortcut: StandardKey.Open; onTriggered: root.addFolder() }
        MenuItem { text: "&Settings"; shortcut: StandardKey.Preferences; onTriggered: root.navigate(root.sections.length - 1) }
        MenuSeparator {}
        MenuItem { text: "&Quit"; shortcut: StandardKey.Quit; onTriggered: Qt.quit() }
    }

    Menu {
        id: viewMenu
        title: "&View"

        Instantiator {
            model: root.sections
            delegate: MenuItem {
                required property var modelData
                required property int index
                text: modelData.name
                shortcut: "Ctrl+" + (index + 1)
                onTriggered: root.navigate(index)
            }
            onObjectAdded: (index, item) => viewMenu.insertItem(index, item)
            onObjectRemoved: (index, item) => viewMenu.removeItem(item)
        }
        MenuSeparator {}
        MenuItem { text: "&Refresh"; shortcut: StandardKey.Refresh; onTriggered: root.refresh() }
        MenuItem { text: "&Back"; enabled: inspector.active; onTriggered: root.back() }
    }

    Menu {
        title: "&Help"

        MenuItem { text: "&About Dockyard"; onTriggered: root.navigate(root.sections.length - 1) }
    }
}
