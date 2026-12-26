import QtQuick
import QtQuick.Controls.Basic

MenuItem {
    id: item

    implicitHeight: 27
    implicitWidth: label.implicitWidth + keys.implicitWidth + 74

    background: Rectangle {
        radius: 4
        color: item.highlighted ? Theme.raised : "transparent"
    }
    indicator: Rectangle {
        x: 9
        anchors.verticalCenter: parent.verticalCenter
        width: 6
        height: 6
        radius: 3
        color: Theme.accent
        visible: item.checked
    }
    arrow: Text {
        anchors { right: parent.right; rightMargin: 9; verticalCenter: parent.verticalCenter }
        visible: item.subMenu !== null
        text: "›"
        color: Theme.dim
        font.pixelSize: 16
    }
    contentItem: Item {
        opacity: item.enabled ? 1 : 0.4
        Text {
            id: label
            anchors { left: parent.left; leftMargin: 17; right: keys.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
            text: item.text
            color: Theme.text
            font.pixelSize: 13
            elide: Text.ElideMiddle
            textFormat: Text.PlainText // Titles come from the file being played.
        }
        Text {
            id: keys
            anchors { right: parent.right; rightMargin: item.subMenu ? 16 : 4; verticalCenter: parent.verticalCenter }
            text: item.action?.keys ?? ""
            color: Theme.dim
            font.pixelSize: 11
        }
    }
}
