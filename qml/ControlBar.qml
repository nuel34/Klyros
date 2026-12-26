import QtQuick

Rectangle {
    id: bar

    required property var app
    property bool showRemaining: false
    readonly property bool roomy: width > 700

    height: 74
    color: Theme.bar

    // Clicks between the buttons must not reach the video underneath.
    MouseArea { anchors.fill: parent }

    SeekBar {
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 12; rightMargin: 12; topMargin: 6 }
    }

    Row {
        id: transport
        anchors { left: parent.left; leftMargin: 8; bottom: parent.bottom; bottomMargin: 8 }
        spacing: 2
        IconButton {
            objectName: "playButton"
            width: 40
            glyph: playback.playing ? "pause" : "play"
            glyphSize: 20
            tip: playback.playing ? qsTr("Pause") : qsTr("Play")
            onClicked: playback.hasMedia ? playback.togglePause()
                     : playlist.count > 0 ? session.play(Math.max(0, playlist.current))
                     : picker.show(FilePicker.OpenMedia)
        }
        IconButton { glyph: "stop"; tip: qsTr("Stop"); enabled: playback.hasMedia; onClicked: playback.stop() }
        IconButton { glyph: "previous"; tip: qsTr("Previous"); enabled: playlist.count > 1; onClicked: session.previous() }
        IconButton { glyph: "next"; tip: qsTr("Next"); enabled: playlist.count > 1; onClicked: session.next() }
        IconButton { glyph: "open"; tip: qsTr("Open files"); onClicked: picker.show(FilePicker.OpenMedia) }
    }

    Text {
        id: clock
        anchors { left: transport.right; leftMargin: 10; verticalCenter: transport.verticalCenter }
        text: bar.showRemaining
              ? "-" + Theme.time(playback.duration - playback.position) + " / " + Theme.time(playback.duration)
              : Theme.time(playback.position) + " / " + Theme.time(playback.duration)
        color: Theme.text
        font { pixelSize: 12; features: { "tnum": 1 } }
        TapHandler { onTapped: bar.showRemaining = !bar.showRemaining }
    }

    Row {
        id: badges
        visible: bar.roomy && playback.hasMedia
        anchors { left: clock.right; leftMargin: 16; verticalCenter: transport.verticalCenter }
        spacing: 5

        component Badge: Rectangle {
            property string label
            property bool lit: true
            visible: label.length > 0
            width: caption.implicitWidth + 10
            height: 17
            radius: 3
            color: "transparent"
            border.color: lit ? Theme.accent : Theme.border
            Text {
                id: caption
                anchors.centerIn: parent
                text: parent.label
                color: parent.lit ? Theme.accent : Theme.dim
                font { pixelSize: 10; bold: true }
                textFormat: Text.PlainText
            }
        }
        Badge {
            label: playback.hasVideo ? (lit ? "H/W" : "S/W") : ""
            lit: (playback.state.hwdec_current ?? "no") !== "no" && (playback.state.hwdec_current ?? "") !== ""
        }
        Badge { lit: false; label: playback.hasVideo ? String(playback.state.video_codec ?? "").split(" ")[0].toUpperCase() : "" }
        Badge { lit: false; label: String(playback.state.audio_codec_name ?? "").toUpperCase() }
        Badge {
            label: Math.abs((playback.state.speed ?? 1) - 1) > 0.001 ? Number(playback.state.speed).toFixed(2).replace(/0$/, "") + "×" : ""
        }
    }

    Row {
        anchors { right: parent.right; rightMargin: 8; verticalCenter: transport.verticalCenter }
        spacing: 2
        IconButton {
            glyph: playback.state.mute ? "muted" : "volume"
            glyphSize: 18
            tip: playback.state.mute ? qsTr("Unmute") : qsTr("Mute")
            onClicked: playback.cycle("mute")
        }
        ThinSlider {
            objectName: "volumeSlider"
            anchors.verticalCenter: parent.verticalCenter
            width: bar.roomy ? 110 : 70
            from: 0
            to: 150
            stepSize: 1
            value: playback.state.volume ?? 100
            opacity: playback.state.mute ? 0.4 : 1
            onMoved: {
                playback.set("volume", value)
                bar.app.say(qsTr("Volume %1%").arg(Math.round(value)))
            }
        }
        Item { width: 6; height: 1 }
        IconButton { visible: bar.roomy; glyph: "tune"; tip: qsTr("Control panel"); active: bar.app.controlsOpen; onClicked: bar.app.controlsOpen = !bar.app.controlsOpen }
        IconButton { objectName: "playlistButton"; glyph: "list"; tip: qsTr("Playlist"); active: bar.app.playlistOpen; onClicked: bar.app.playlistOpen = !bar.app.playlistOpen }
        IconButton { glyph: bar.app.fullscreen ? "windowed" : "fullscreen"; tip: qsTr("Full screen"); onClicked: bar.app.toggleFullscreen() }
    }
}
