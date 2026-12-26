import QtQuick
import QtQuick.Controls.Basic

Popup {
    id: help

    property var entries: []

    anchors.centerIn: parent
    width: Math.min(720, (parent?.width ?? 720) - 40)
    height: Math.min(520, (parent?.height ?? 520) - 40)
    modal: true
    focus: true
    padding: 16
    background: Rectangle { radius: 8; color: Theme.panel; border.color: Theme.border }

    contentItem: Item {
        Text { id: heading; text: qsTr("Keyboard shortcuts"); color: Theme.text; font { pixelSize: 14; bold: true } }
        GridView {
            anchors { top: heading.bottom; topMargin: 10; left: parent.left; right: parent.right; bottom: parent.bottom }
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            cellWidth: width / Math.max(1, Math.floor(width / 300))
            cellHeight: 24
            model: help.entries
            ScrollBar.vertical: ScrollBar {}
            delegate: Item {
                required property var modelData
                width: GridView.view.cellWidth
                height: 24
                Text {
                    width: 118
                    text: modelData.keys.join("  /  ")
                    color: Theme.accent
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text { x: 126; width: parent.width - 134; text: modelData.label; color: Theme.text; font.pixelSize: 12; elide: Text.ElideRight }
            }
        }
    }
}
