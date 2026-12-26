import QtQuick
import QtQuick.Controls.Basic

Popup {
    id: dialog

    property string title
    property string hint
    property var accept: text => true

    anchors.centerIn: parent
    width: Math.min(460, (parent?.width ?? 460) - 40)
    modal: true
    focus: true
    padding: 16
    background: Rectangle { radius: 8; color: Theme.panel; border.color: Theme.border }
    onOpened: { field.clear(); field.forceActiveFocus() }

    contentItem: Column {
        spacing: 10
        Text { text: dialog.title; color: Theme.text; font { pixelSize: 14; bold: true } }
        TextField {
            id: field
            objectName: "promptField"
            width: parent.width
            height: 32
            color: Theme.text
            placeholderText: dialog.hint
            placeholderTextColor: Theme.dim
            font.pixelSize: 13
            background: Rectangle { radius: 5; color: Theme.bar; border.color: Theme.accent }
            onAccepted: if (dialog.accept(text)) dialog.close()
        }
        Row {
            anchors.right: parent.right
            spacing: 6
            TextButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            TextButton { text: qsTr("OK"); active: true; onClicked: field.accepted() }
        }
    }
}
