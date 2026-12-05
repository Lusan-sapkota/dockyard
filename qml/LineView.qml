import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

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
    // Every line, including appended ones, while rows holds only the matching ones.
    property var all: []
    property bool stick: true

    function matches(line) { return search.text === "" || pattern.test(line) }
    function rowsOf(list) { return list.filter(matches).map(line => ({ line: line })) }

    function rebuild() {
        all = lines.slice()
        rows.clear()
        rows.append(rowsOf(all))
        stick = true
    }

    // Adds new lines without rebuilding the list, after dropping the oldest ones.
    function append(newLines, dropped) {
        const combined = all.concat(newLines)
        const removed = combined.slice(0, dropped).filter(matches).length
        all = combined.slice(dropped)
        rows.append(rowsOf(newLines))
        if (removed > 0)
            rows.remove(0, removed)
    }

    onLinesChanged: rebuild()

    ListModel { id: rows }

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
            onTextChanged: root.rebuild()
        }
        Label {
            visible: search.text !== ""
            text: list.count + " of " + root.all.length + " lines"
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
            onCountChanged: if (root.follow && root.stick && search.text === "") positionViewAtEnd()

            delegate: Rectangle {
                required property string line
                required property int index

                width: ListView.view.width
                height: lineText.implicitHeight
                color: index % 2 ? Qt.alpha(Theme.text, 0.035) : "transparent"
                ListView.onReused: lineText.deselect()

                TextEdit {
                    id: lineText
                    width: parent.width
                    text: search.text === "" ? line : root.highlighted(line)
                    readOnly: true
                    selectByMouse: true
                    textFormat: search.text === "" ? TextEdit.PlainText : TextEdit.RichText
                    wrapMode: TextEdit.WrapAtWordBoundaryOrAnywhere
                    color: root.lineColor(line)
                    selectionColor: Qt.alpha(Theme.accent, 0.35)
                    selectedTextColor: Theme.text
                    font.family: "monospace"
                    font.pixelSize: Theme.captionSize
                    topPadding: 4
                    bottomPadding: 4
                    leftPadding: Theme.spacing
                    rightPadding: Theme.spacing + 44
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
            onClicked: inspector.copyText(root.all.filter(root.matches).join("\n"))
        }
    }
}
