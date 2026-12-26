import QtQuick

Rectangle {
    id: panel

    required property var app
    property int tab: 0

    width: 360
    height: head.height + pages.children[tab].height + 34
    radius: 8
    color: Theme.panel
    border.color: Theme.border

    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: wheel => wheel.accepted = true }

    Row {
        id: head
        x: 12
        y: 10
        spacing: 5
        Repeater {
            model: [qsTr("Video"), qsTr("Audio"), qsTr("Subtitles"), qsTr("Playback")]
            TextButton {
                required property int index
                required property string modelData
                text: modelData
                active: panel.tab === index
                onClicked: panel.tab = index
            }
        }
    }
    IconButton {
        anchors { right: parent.right; top: parent.top; margins: 7 }
        glyph: "close"
        glyphSize: 11
        tip: qsTr("Close")
        onClicked: panel.app.controlsOpen = false
    }

    Item {
        id: pages
        anchors { left: parent.left; right: parent.right; top: head.bottom; margins: 12 }

        Column {
            width: parent.width
            visible: panel.tab === 0
            Repeater {
                model: [[qsTr("Brightness"), "brightness"], [qsTr("Contrast"), "contrast"],
                        [qsTr("Saturation"), "saturation"], [qsTr("Gamma"), "gamma"], [qsTr("Hue"), "hue"]]
                SettingRow {
                    required property var modelData
                    label: modelData[0]
                    from: -100
                    to: 100
                    value: playback.state[modelData[1]] ?? 0
                    onChanged: value => playback.set(modelData[1], value)
                }
            }
            SettingRow {
                label: qsTr("Zoom")
                from: -1
                to: 2
                step: 0.05
                value: playback.state.video_zoom ?? 0
                shown: Math.round(Math.pow(2, value) * 100) + "%"
                onChanged: value => playback.set("video-zoom", value)
            }
            Item { width: 1; height: 6 }
            TextButton { text: qsTr("Reset"); onClicked: panel.app.resetPicture() }
        }

        Column {
            width: parent.width
            visible: panel.tab === 1
            spacing: 8
            Row {
                id: bands
                width: parent.width
                Repeater {
                    model: ["31", "62", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"]
                    Column {
                        id: band
                        required property int index
                        required property string modelData
                        readonly property real gain: playback.equalizer[index]
                        width: bands.width / 10
                        spacing: 3
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: Math.round(band.gain)
                            color: Theme.text
                            font.pixelSize: 10
                        }
                        Item {
                            width: parent.width
                            height: 104
                            ThinSlider {
                                anchors.centerIn: parent
                                width: 104
                                rotation: -90
                                from: -12
                                to: 12
                                stepSize: 1
                                origin: 0
                                value: band.gain
                                onMoved: {
                                    const gains = playback.equalizer.slice()
                                    gains[band.index] = value
                                    playback.setEqualizer(gains)
                                }
                            }
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: band.modelData
                            color: Theme.dim
                            font.pixelSize: 10
                        }
                    }
                }
            }
            Flow {
                width: parent.width
                spacing: 5
                Repeater {
                    model: [[qsTr("Flat"), [0, 0, 0, 0, 0, 0, 0, 0, 0, 0]], [qsTr("Bass"), [6, 5, 4, 2, 0, 0, 0, 0, 0, 0]],
                            [qsTr("Voice"), [-4, -3, -1, 1, 3, 4, 4, 2, 0, -2]], [qsTr("Rock"), [4, 3, 1, 0, -1, 0, 1, 3, 4, 4]],
                            [qsTr("Movie"), [3, 3, 1, 0, 1, 2, 2, 1, 2, 2]]]
                    TextButton {
                        required property var modelData
                        text: modelData[0]
                        active: modelData[1].every((gain, i) => gain === playback.equalizer[i])
                        onClicked: playback.setEqualizer(modelData[1])
                    }
                }
            }
            TextButton { text: qsTr("Even out loudness"); active: playback.normalize; onClicked: playback.setNormalize(!playback.normalize) }
            SettingRow {
                label: qsTr("Sync")
                from: -3
                to: 3
                step: 0.05
                value: playback.state.audio_delay ?? 0
                shown: value.toFixed(2) + " s"
                onChanged: value => playback.set("audio-delay", value)
            }
        }

        Column {
            width: parent.width
            visible: panel.tab === 2
            SettingRow {
                label: qsTr("Sync")
                from: -10
                to: 10
                step: 0.1
                value: playback.state.sub_delay ?? 0
                shown: value.toFixed(1) + " s"
                onChanged: value => playback.set("sub-delay", value)
            }
            SettingRow {
                label: qsTr("Size")
                from: 0.4
                to: 2.5
                step: 0.05
                standard: 1
                value: playback.state.sub_scale ?? 1
                shown: Math.round(value * 100) + "%"
                onChanged: value => playback.set("sub-scale", value)
            }
            SettingRow {
                label: qsTr("Position")
                from: 0
                to: 110
                standard: 100
                value: playback.state.sub_pos ?? 100
                onChanged: value => playback.set("sub-pos", value)
            }
        }

        Column {
            width: parent.width
            visible: panel.tab === 3
            spacing: 8
            SettingRow {
                label: qsTr("Speed")
                from: 0.25
                to: 4
                step: 0.05
                standard: 1
                value: playback.state.speed ?? 1
                shown: value.toFixed(2) + "×"
                onChanged: value => playback.set("speed", value)
            }
            Row {
                spacing: 5
                TextButton { text: qsTr("Repeat from"); enabled: playback.hasMedia; onClicked: playback.setLoopStart() }
                TextButton { text: qsTr("Repeat to"); enabled: playback.hasMedia; onClicked: playback.setLoopEnd() }
                TextButton { text: qsTr("Clear"); enabled: playback.hasMedia; onClicked: playback.clearLoop() }
            }
            Row {
                spacing: 5
                TextButton { text: qsTr("Previous frame"); enabled: playback.hasVideo; onClicked: playback.stepFrame(false) }
                TextButton { text: qsTr("Next frame"); enabled: playback.hasVideo; onClicked: playback.stepFrame(true) }
            }
        }
    }
}
