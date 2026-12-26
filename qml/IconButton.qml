import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

AbstractButton {
    id: control

    property string glyph
    property string tip
    property real glyphSize: 16
    property bool active: false

    implicitWidth: 32
    implicitHeight: 32
    // The keyboard belongs to the player; a focused button would swallow Space.
    focusPolicy: Qt.NoFocus
    opacity: enabled ? 1 : 0.35
    Accessible.name: tip

    background: Rectangle {
        radius: 5
        color: control.down ? Theme.border : control.hovered ? Theme.raised : "transparent"
    }

    contentItem: Item {
        Shape {
            anchors.centerIn: parent
            width: 24
            height: 24
            scale: control.glyphSize / 24
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: -1
                fillRule: ShapePath.OddEvenFill
                fillColor: control.active ? Theme.accent : Theme.text
                PathSvg { path: Theme.icons[control.glyph] || "" }
            }
        }
    }

    ToolTip.visible: hovered && tip.length > 0
    ToolTip.delay: 600
    ToolTip.text: tip
}
