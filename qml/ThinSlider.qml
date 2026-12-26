import QtQuick
import QtQuick.Controls.Basic

Slider {
    id: control

    // Where the coloured part starts; the middle for values that go both ways.
    property real origin: from
    readonly property real originPosition: (origin - from) / (to - from)

    focusPolicy: Qt.NoFocus
    implicitHeight: 20
    implicitWidth: 120
    padding: 0
    leftPadding: 6
    rightPadding: 6

    background: Rectangle {
        x: control.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        width: control.availableWidth
        height: 4
        radius: 2
        color: Theme.border
        Rectangle {
            x: parent.width * Math.min(control.originPosition, control.visualPosition)
            width: parent.width * Math.abs(control.visualPosition - control.originPosition)
            height: parent.height
            radius: 2
            color: Theme.accent
        }
    }
    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * control.availableWidth - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        height: 12
        radius: 6
        color: control.pressed ? Theme.accent : Theme.text
    }
}
