import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: panel

    property alias searching: search.activeFocus

    width: 290
    color: Theme.panel

    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
    Rectangle { width: 1; height: parent.height; color: Theme.border }

    Item {
        id: head
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8 }
        height: 28
        TextField {
            id: search
            anchors { left: parent.left; right: tools.left; rightMargin: 6; verticalCenter: parent.verticalCenter }
            height: 28
            placeholderText: qsTr("Search %1 items").arg(playlist.count)
            placeholderTextColor: Theme.dim
            color: Theme.text
            font.pixelSize: 12
            background: Rectangle { radius: 5; color: Theme.bar; border.color: search.activeFocus ? Theme.accent : Theme.border }
            Keys.onEscapePressed: { clear(); focus = false }
            onAccepted: focus = false
        }
        Row {
            id: tools
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            IconButton { width: 28; height: 28; glyphSize: 15; glyph: "shuffle"; tip: qsTr("Shuffle"); active: playlist.shuffle; onClicked: playlist.shuffle = !playlist.shuffle }
            IconButton {
                width: 28
                height: 28
                glyphSize: 15
                glyph: "repeat"
                active: playlist.repeat !== Playlist.RepeatOff
                tip: [qsTr("Repeat is off"), qsTr("Repeating all"), qsTr("Repeating one")][playlist.repeat]
                onClicked: playlist.repeat = (playlist.repeat + 1) % 3
                Text {
                    visible: playlist.repeat === Playlist.RepeatOne
                    anchors { right: parent.right; bottom: parent.bottom; margins: 2 }
                    text: "1"
                    color: Theme.accent
                    font { pixelSize: 9; bold: true }
                }
            }
        }
    }

    ListView {
        id: list
        objectName: "playlistView"
        anchors { left: parent.left; right: parent.right; top: head.bottom; bottom: foot.top; margins: 6 }
        clip: true
        model: playlist
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Connections {
            target: playlist
            function onCurrentChanged() { list.positionViewAtIndex(playlist.current, ListView.Contain) }
        }

        delegate: Rectangle {
            id: row
            required property int index
            required property string title
            required property bool isCurrent
            readonly property bool matches: search.text === "" || title.toLowerCase().includes(search.text.toLowerCase())

            width: ListView.view.width
            height: matches ? 28 : 0
            visible: matches
            radius: 4
            color: isCurrent ? Theme.raised : hover.hovered ? "#232529" : "transparent"

            HoverHandler { id: hover }
            Text {
                anchors { left: parent.left; leftMargin: 8; right: removeButton.left; verticalCenter: parent.verticalCenter }
                text: (row.index + 1) + ".  " + row.title
                color: row.isCurrent ? Theme.accent : Theme.text
                font.pixelSize: 12
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
            }
            MouseArea {
                anchors.fill: parent
                preventStealing: true
                onDoubleClicked: session.play(row.index)
                // Dragging moves the row past its neighbours, unless a search hides some.
                onPositionChanged: mouse => {
                    if (search.text !== "")
                        return
                    const target = list.indexAt(10, mapToItem(list.contentItem, 0, mouse.y).y)
                    if (target >= 0 && target !== row.index)
                        playlist.move(row.index, target)
                }
            }
            IconButton {
                id: removeButton
                anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
                visible: hover.hovered
                width: 24
                height: 24
                glyph: "close"
                glyphSize: 10
                tip: qsTr("Remove from playlist")
                onClicked: playlist.remove(row.index)
            }
        }

        Text {
            anchors.centerIn: parent
            visible: playlist.count === 0
            width: parent.width - 40
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Drop files or folders here")
            color: Theme.dim
            font.pixelSize: 12
        }
    }

    Row {
        id: foot
        anchors { left: parent.left; bottom: parent.bottom; margins: 8 }
        spacing: 5
        TextButton { text: qsTr("Add"); onClicked: picker.show(FilePicker.AddMedia) }
        TextButton { text: qsTr("Sort"); enabled: playlist.count > 1; onClicked: playlist.sort() }
        TextButton { text: qsTr("Save"); enabled: playlist.count > 0; onClicked: picker.show(FilePicker.SavePlaylist) }
        TextButton { text: qsTr("Clear"); enabled: playlist.count > 0; onClicked: playlist.clear() }
    }
}
