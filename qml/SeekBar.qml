import QtQuick

Item {
    id: bar

    readonly property real length: playback.duration
    readonly property bool ready: length > 0 && playback.state.seekable !== false
    readonly property real pointed: Math.max(0, Math.min(1, area.mouseX / Math.max(1, width))) * length
    property real dragged: -1

    height: 18

    function at(seconds) { return length > 0 ? Math.max(0, Math.min(1, seconds / length)) * width : 0 }

    function chapterAt(seconds) {
        let name = ""
        for (const chapter of playback.state.chapter_list ?? []) {
            if (chapter.time <= seconds)
                name = chapter.title ?? ""
        }
        return name
    }

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: area.containsMouse || area.pressed ? 7 : 5
        radius: height / 2
        color: Theme.border

        Rectangle {
            width: bar.at(bar.dragged >= 0 ? bar.dragged : playback.position)
            height: parent.height
            radius: height / 2
            color: Theme.accent
        }
        // The section being repeated.
        Rectangle {
            readonly property real start: Number(playback.state.ab_loop_a)
            readonly property real end: Number(playback.state.ab_loop_b)
            visible: !isNaN(start) && bar.ready
            x: bar.at(start)
            width: isNaN(end) ? 2 : Math.max(2, bar.at(end) - x)
            anchors.verticalCenter: parent.verticalCenter
            height: parent.height + 6
            color: "transparent"
            border.color: "#6cb6ff"
            radius: 2
        }
    }
    Repeater {
        model: bar.ready ? playback.state.chapter_list ?? [] : []
        Rectangle {
            required property var modelData
            visible: modelData.time > 0
            x: bar.at(modelData.time)
            anchors.verticalCenter: parent.verticalCenter
            width: 2
            height: track.height
            color: Theme.bar
        }
    }
    Repeater {
        model: bar.ready ? session.bookmarks : []
        Rectangle {
            required property real modelData
            x: bar.at(modelData) - 2
            width: 5
            height: 5
            radius: 2.5
            color: Theme.text
        }
    }

    MouseArea {
        id: area
        objectName: "seekArea"
        anchors.fill: parent
        enabled: bar.ready
        hoverEnabled: true
        preventStealing: true

        function scrub() {
            bar.dragged = bar.pointed
            playback.seek(bar.dragged, false)
        }
        onPressed: scrub()
        onPositionChanged: {
            if (pressed)
                scrub()
            if (playback.hasVideo && playback.mediaPath.startsWith("/"))
                thumbnails.request(playback.mediaPath, bar.pointed)
        }
        onReleased: {
            playback.seek(bar.pointed)
            bar.dragged = -1
        }
    }

    Rectangle {
        id: preview
        visible: area.enabled && (area.containsMouse || area.pressed)
        x: Math.max(0, Math.min(bar.width - width, area.mouseX - width / 2))
        y: -height - 8
        width: Math.max(caption.implicitWidth + 16, picture.visible ? picture.width + 8 : 0)
        height: caption.height + 8 + (picture.visible ? picture.height + 4 : 0)
        radius: 5
        color: Theme.panel
        border.color: Theme.border

        ThumbnailItem {
            id: picture
            objectName: "thumbnail"
            visible: playback.hasVideo && playback.mediaPath.startsWith("/")
            x: 4
            y: 4
            width: 208
            height: 117
            source: thumbnails
        }
        Text {
            id: caption
            anchors { bottom: parent.bottom; bottomMargin: 4; horizontalCenter: parent.horizontalCenter }
            width: Math.min(implicitWidth, 200)
            text: Theme.time(bar.pointed) + (bar.chapterAt(bar.pointed) ? "  " + bar.chapterAt(bar.pointed) : "")
            color: Theme.text
            font.pixelSize: 12
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }
    }
}
