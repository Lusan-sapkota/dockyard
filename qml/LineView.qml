import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Dockyard.Ui

ColumnLayout {
    id: root

    property var lines: []
    // Colours error and warning lines, for logs.
    property bool levels: false
    property bool follow: false
    property string accessibleName
    // Extra controls shown after the filter field.
    default property alias tools: toolRow.data

    readonly property bool searching: search.activeFocus
    readonly property var pattern: matcher(search.text)
    // A LogFeed to follow, used instead of lines.
    property alias feed: rows.feed
    readonly property int total: rows.total
    property bool stick: true

    onLinesChanged: if (!feed) rows.setLines(lines)

    LineModel {
        id: rows
        filter: search.text
        onReplaced: root.stick = true
    }

    function focusSearch() {
        search.forceActiveFocus()
        search.selectAll()
    }

    // Regex like rg with smart case, plain text when the regex is invalid.
    function matcher(text) {
        const flags = text === text.toLowerCase() ? "i" : ""
        try {
            return new RegExp(text, flags)
        } catch (error) {
            return new RegExp(text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), flags)
        }
    }

    function escaped(text) {
        return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    }

    // Wraps every match in a coloured span, keeping spaces as they are.
    function highlighted(line) {
        const re = new RegExp(pattern.source, pattern.flags + "g")
        const mark = Qt.tint(Theme.card, Qt.alpha(Theme.warning, 0.45))
        let out = "", last = 0, match
        while ((match = re.exec(line)) !== null) {
            if (match[0] === "") {
                re.lastIndex++
                continue
            }
            out += escaped(line.slice(last, match.index)) + "<span style=\"background-color:" + mark + "\">" + escaped(match[0]) + "</span>"
            last = match.index + match[0].length
        }
        return "<span style=\"white-space:pre-wrap\">" + out + escaped(line.slice(last)) + "</span>"
    }

    function lineColor(line) {
        if (!levels) return Theme.text
        if (/\b(ERR|ERROR|FATAL|CRIT|CRITICAL|PANIC)\b/i.test(line)) return Theme.stopped
        if (/\b(WRN|WARN|WARNING)\b/i.test(line)) return Theme.warning
        return Theme.text
    }

    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: Theme.spacing

        SearchInput {
            id: search
            Layout.fillWidth: true
            placeholderText: "Filter lines, regex works"
            Accessible.name: "Filter " + root.accessibleName
            Keys.onEscapePressed: text !== "" ? clear() : list.forceActiveFocus()
        }
        Label {
            visible: search.text !== ""
            text: list.count + " of " + rows.total + " lines"
            color: Theme.muted
        }
        RowLayout {
            id: toolRow
            Layout.fillWidth: false
            spacing: Theme.spacing
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Theme.radiusLarge
        color: Theme.card
        border.width: 1
        border.color: Theme.border

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: 4
            clip: true
            reuseItems: true
            model: rows
            Accessible.name: root.accessibleName
            ScrollBar.vertical: AppScrollBar { id: scrollBar }
            // Scrolling up stops the jump to new lines until the view is back at the end.
            onContentYChanged: if (moving || scrollBar.pressed) root.stick = atYEnd
            // Moving a hidden list still builds rows, so it only follows the end while shown.
            function keepAtEnd() { if (root.follow && root.stick && search.text === "" && visible) positionViewAtEnd() }
            onCountChanged: keepAtEnd()
            onVisibleChanged: keepAtEnd()

            delegate: Rectangle {
                id: row

                required property string line
                required property int index
                readonly property bool marked: search.text !== ""

                width: ListView.view.width
                height: label.implicitHeight
                color: index % 2 ? Qt.alpha(Theme.text, 0.035) : "transparent"
                ListView.onReused: if (editor.item) editor.item.deselect()

                component LineText: TextEdit {
                    width: row.width
                    text: row.marked ? root.highlighted(row.line) : row.line
                    textFormat: row.marked ? TextEdit.RichText : TextEdit.PlainText
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WrapAtWordBoundaryOrAnywhere
                    color: root.lineColor(row.line)
                    selectionColor: Qt.alpha(Theme.accent, 0.35)
                    selectedTextColor: Theme.text
                    font.family: "monospace"
                    font.pixelSize: Theme.captionSize
                    topPadding: 4
                    bottomPadding: 4
                    leftPadding: Theme.spacing
                    rightPadding: Theme.spacing + 44
                }

                Text {
                    id: label
                    width: row.width
                    opacity: editor.item ? 0 : 1
                    text: row.marked ? root.highlighted(row.line) : row.line
                    textFormat: row.marked ? Text.RichText : Text.PlainText
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    color: root.lineColor(row.line)
                    font.family: "monospace"
                    font.pixelSize: Theme.captionSize
                    topPadding: 4
                    bottomPadding: 4
                    leftPadding: Theme.spacing
                    rightPadding: Theme.spacing + 44
                }

                // A TextEdit per row is heavy with long logs, so only the row under the pointer can be selected.
                HoverHandler { id: hover }
                Loader {
                    id: editor
                    active: hover.hovered || (item !== null && item.selectedText !== "")
                    sourceComponent: LineText {}
                }
            }
        }

        Label {
            anchors.centerIn: parent
            visible: search.text !== "" && list.count === 0
            text: "No matching lines"
            color: Theme.muted
        }

        CopyButton {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            visible: list.count > 0
            label: search.text === "" ? "Copy all" : "Copy matching lines"
            onClicked: inspector.copyText(rows.joined())
        }
    }
}
