import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: control

    property bool active: false

    implicitHeight: 26
    implicitWidth: label.implicitWidth + 20
    focusPolicy: Qt.NoFocus
    opacity: enabled ? 1 : 0.4

    background: Rectangle {
        radius: 5
        color: control.active ? Theme.accent : control.hovered ? Theme.border : Theme.raised
    }
    contentItem: Text {
        id: label
        text: control.text
        color: control.active ? Theme.accentText : Theme.text
        font.pixelSize: 12
        textFormat: Text.PlainText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
