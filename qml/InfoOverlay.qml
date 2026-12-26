import QtQuick

Rectangle {
    id: info

    readonly property var video: playback.state.video_params ?? ({})
    readonly property var audio: playback.state.audio_params ?? ({})
    function rate(bits) { return bits ? Math.round(bits / 1000).toLocaleString(Qt.locale("C"), "f", 0) + " kbps" : "" }
    readonly property var lines: [
        [qsTr("File"), session.title],
        [qsTr("Format"), playback.state.file_format ?? ""],
        [qsTr("Video"), playback.hasVideo ? [playback.state.video_codec, video.w ? video.w + "×" + video.h : "",
            playback.state.container_fps ? Number(playback.state.container_fps).toFixed(3) + " fps" : "",
            rate(playback.state.video_bitrate)].filter(Boolean).join(",  ") : ""],
        [qsTr("Colour"), playback.hasVideo ? [video.pixelformat, video.colormatrix, video.gamma].filter(Boolean).join(",  ") : ""],
        [qsTr("Decoder"), playback.hasVideo ? ((playback.state.hwdec_current ?? "no") === "no" || !playback.state.hwdec_current
            ? qsTr("Software") : qsTr("Hardware (%1)").arg(playback.state.hwdec_current)) : ""],
        [qsTr("Dropped"), playback.hasVideo ? qsTr("%1 frames").arg(playback.state.frame_drop_count ?? 0) : ""],
        [qsTr("Audio"), [playback.state.audio_codec_name, audio.samplerate ? audio.samplerate + " Hz" : "", audio["hr-channels"],
            rate(playback.state.audio_bitrate)].filter(Boolean).join(",  ")]
    ].filter(line => line[1])

    width: Math.min(column.implicitWidth, 560) + 24
    height: column.height + 20
    radius: 7
    color: "#d017181b"

    Column {
        id: column
        x: 12
        y: 10
        spacing: 4
        Repeater {
            model: info.lines
            Row {
                required property var modelData
                spacing: 10
                Text { width: 62; text: parent.modelData[0]; color: Theme.dim; font.pixelSize: 12 }
                Text { width: Math.min(implicitWidth, 480); text: parent.modelData[1]; color: Theme.text; font.pixelSize: 12; elide: Text.ElideMiddle; textFormat: Text.PlainText }
            }
        }
    }
}
