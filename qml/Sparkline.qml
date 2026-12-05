import QtQuick

Canvas {
    id: root

    property var values: []
    property real maximum: 1
    property int capacity: 60
    property color color: Theme.accent

    implicitHeight: 44
    onValuesChanged: requestPaint()
    onMaximumChanged: requestPaint()
    onColorChanged: requestPaint()
    onWidthChanged: requestPaint()

    // Newest value sits at the right edge, so the line grows in from the left as samples arrive.
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        if (values.length < 2 || maximum <= 0)
            return
        const step = width / (capacity - 1)
        const x = i => width - (values.length - 1 - i) * step
        const y = v => height - 2 - (height - 4) * Math.min(1, v / maximum)
        ctx.beginPath()
        ctx.moveTo(x(0), y(values[0]))
        for (let i = 1; i < values.length; i++)
            ctx.lineTo(x(i), y(values[i]))
        ctx.strokeStyle = color
        ctx.lineWidth = 1.5
        ctx.stroke()
        ctx.lineTo(width, height)
        ctx.lineTo(x(0), height)
        ctx.closePath()
        ctx.fillStyle = Qt.alpha(color, 0.15)
        ctx.fill()
    }
}
