import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Klyro 1.0

ApplicationWindow {
    width: 1280
    height: 720
    visible: true
    title: playback.mediaPath.length > 0
           ? "Klyro - " + playback.mediaPath
           : "Klyro"

    color: "black"

    FileDialog {
        id: fileDialog
        title: "Open media"
        onAccepted: playback.openUrl(selectedFile)
    }

    Column {
        anchors.fill: parent

        MpvVideoItem {
            width: parent.width
            height: parent.height - controls.height
            controller: playback
        }

        Rectangle {
            id: controls
            width: parent.width
            height: 48
            color: "#202124"

            Row {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 8

                Button {
                    text: "Open"
                    onClicked: fileDialog.open()
                }
                Button {
                    text: playback.playing ? "Pause" : "Play"
                    onClicked: playback.togglePause()
                }
                Button {
                    text: "Stop"
                    onClicked: playback.stop()
                }
                Slider {
                    width: 500
                    from: 0
                    to: Math.max(playback.duration, 1)
                    value: playback.position
                    onMoved: playback.seek(value)
                }
            }
        }
    }

    Connections {
        target: playback
        function onErrorOccurred(message) {
            console.error(message)
        }
    }
}
