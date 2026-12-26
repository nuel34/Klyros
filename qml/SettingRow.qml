import QtQuick

// One adjustable value: name, slider, number. Double-click resets it.
Item {
    id: row

    property string label
    property real value
    property real from
    property real to
    property real standard: 0
    property real step: 1
    property string shown: value.toFixed(step < 1 ? (step < 0.1 ? 2 : 1) : 0)
    signal changed(real value)

    width: parent ? parent.width : 300
    height: 26

    Text {
        id: name
        anchors.verticalCenter: parent.verticalCenter
        width: 84
        text: row.label
        color: Theme.dim
        font.pixelSize: 12
        elide: Text.ElideRight
    }
    ThinSlider {
        anchors { left: name.right; right: number.left; verticalCenter: parent.verticalCenter }
        from: row.from
        to: row.to
        stepSize: row.step
        origin: Math.max(row.from, Math.min(row.standard, row.to))
        value: row.value
        onMoved: row.changed(value)
    }
    Text {
        id: number
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        width: 48
        horizontalAlignment: Text.AlignRight
        text: row.shown
        color: Theme.text
        font.pixelSize: 12
    }
    TapHandler { onDoubleTapped: row.changed(row.standard) }
}
