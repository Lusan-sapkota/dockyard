pragma Singleton
import QtQuick

QtObject {
    id: theme

    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property SystemPalette system: SystemPalette {}

    readonly property color accent: dark ? "#3B8BFF" : "#2563EB"
    readonly property color running: dark ? "#1FD6A0" : "#12B886"
    readonly property color stopped: dark ? "#FF5C6C" : "#E5384F"
    readonly property color warning: dark ? "#FFB020" : "#D97706"
    readonly property color info: dark ? "#19B5E8" : "#0891B2"

    readonly property color page: system.window
    readonly property color sidebar: dark ? Qt.lighter(system.window, 1.2) : Qt.darker(system.window, 1.05)
    readonly property color card: dark ? Qt.lighter(system.window, 1.25) : Qt.lighter(system.base, 1.0)
    readonly property color border: Qt.alpha(system.windowText, dark ? 0.14 : 0.12)
    readonly property color hover: Qt.alpha(system.windowText, 0.06)
    readonly property color text: system.windowText
    readonly property color muted: Qt.alpha(system.windowText, 0.6)

    readonly property int radius: 8
    readonly property int radiusLarge: 12
    readonly property int spacing: 12
    readonly property int titleSize: 22
    readonly property int headingSize: 16
    readonly property int captionSize: 12
}
