pragma Singleton
import QtQuick

QtObject {
    id: theme

    // SystemPalette ignores the color scheme override, so surfaces come from this flag.
    readonly property bool dark: appSettings.theme === "dark"
        || (appSettings.theme === "system" && Application.styleHints.colorScheme === Qt.ColorScheme.Dark)

    readonly property color accent: dark ? "#3B8BFF" : "#2563EB"
    readonly property color running: dark ? "#1FD6A0" : "#12B886"
    readonly property color stopped: dark ? "#FF5C6C" : "#E5384F"
    readonly property color warning: dark ? "#FFB020" : "#D97706"
    readonly property color info: dark ? "#19B5E8" : "#0891B2"

    readonly property color page: dark ? "#17191E" : "#F4F5F7"
    readonly property color sidebar: dark ? "#1D2026" : "#EBEDF0"
    readonly property color card: dark ? "#22262D" : "#FFFFFF"
    readonly property color text: dark ? "#E7E9ED" : "#1B1E24"
    readonly property color border: Qt.alpha(text, dark ? 0.14 : 0.12)
    readonly property color hover: Qt.alpha(text, 0.06)
    readonly property color muted: Qt.alpha(text, 0.6)

    readonly property int radius: 8
    readonly property int radiusLarge: 12
    readonly property int spacing: 12
    readonly property int titleSize: 22
    readonly property int headingSize: 16
    readonly property int captionSize: 12
}
