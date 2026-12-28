import QtQuick

Rectangle {
    id: bar

    required property var app

    height: 32
    color: Theme.bar

    DragHandler { target: null; onActiveChanged: if (active) bar.app.startSystemMove() }
    TapHandler { onDoubleTapped: bar.app.toggleMaximized() }

    IconButton {
        id: menuButton
        objectName: "menuButton"
        anchors { left: parent.left; leftMargin: 4; verticalCenter: parent.verticalCenter }
        height: 26
        glyph: "menu"
        glyphSize: 14
        tip: qsTr("Menu")
        onClicked: bar.app.openMenu(menuButton, 0, menuButton.height + 4)
    }
    Text {
        id: brand
        anchors { left: menuButton.right; leftMargin: 6; verticalCenter: parent.verticalCenter }
        text: "Playfern"
        color: Theme.accent
        font { pixelSize: 13; bold: true }
    }
    Text {
        anchors { left: brand.right; leftMargin: 12; right: buttons.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
        text: (playlist.current >= 0 && playlist.count > 1 ? "[" + (playlist.current + 1) + "/" + playlist.count + "]  " : "") + session.title
        color: Theme.text
        font.pixelSize: 12
        elide: Text.ElideMiddle
        textFormat: Text.PlainText
    }
    Row {
        id: buttons
        anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
        IconButton { height: 26; glyph: "minimize"; glyphSize: 13; tip: qsTr("Minimize"); onClicked: bar.app.showMinimized() }
        IconButton { height: 26; glyph: "maximize"; glyphSize: 13; tip: qsTr("Maximize"); onClicked: bar.app.toggleMaximized() }
        IconButton { height: 26; glyph: "close"; glyphSize: 13; tip: qsTr("Close"); onClicked: bar.app.close() }
    }
}
