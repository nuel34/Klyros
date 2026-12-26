import QtQuick

PlayerMenu {
    id: menu

    required property var app

    PlayerMenu {
        title: qsTr("Open")
        MenuAction { text: qsTr("Files…"); keys: "F3"; onTriggered: picker.show(FilePicker.OpenMedia) }
        MenuAction { text: qsTr("Folder…"); keys: "F2"; onTriggered: picker.show(FilePicker.OpenFolder) }
        MenuAction { text: qsTr("Web address…"); keys: "Ctrl+U"; onTriggered: menu.app.askAddress() }
        ChoiceMenu {
            title: qsTr("Recent")
            choices: session.recent.map(item => ({ text: item.title, run: () => session.open([item.media]) }))
        }
    }
    MenuLine {}
    MenuAction {
        text: playback.playing ? qsTr("Pause") : qsTr("Play")
        keys: "Space"
        enabled: playback.hasMedia
        onTriggered: playback.togglePause()
    }
    MenuAction { text: qsTr("Stop"); keys: "F4"; enabled: playback.hasMedia; onTriggered: playback.stop() }
    MenuAction { text: qsTr("Previous"); keys: "Page Up"; onTriggered: session.previous() }
    MenuAction { text: qsTr("Next"); keys: "Page Down"; onTriggered: session.next() }
    PlayerMenu {
        title: qsTr("Playback")
        enabled: playback.hasMedia
        ChoiceMenu {
            title: qsTr("Speed")
            choices: [0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 3].map(speed => ({
                text: speed + "×",
                checked: Math.abs((playback.state.speed ?? 1) - speed) < 0.001,
                run: () => playback.set("speed", speed)
            }))
        }
        ChoiceMenu {
            title: qsTr("Chapters")
            choices: (playback.state.chapter_list ?? []).map((chapter, index) => ({
                text: Theme.time(chapter.time) + "  " + (chapter.title || qsTr("Chapter %1").arg(index + 1)),
                checked: playback.state.chapter === index,
                run: () => playback.set("chapter", index)
            }))
        }
        ChoiceMenu {
            title: qsTr("Bookmarks")
            choices: session.bookmarks.map(mark => ({ text: Theme.time(mark), run: () => playback.seek(mark) }))
        }
        MenuAction { text: qsTr("Add or remove bookmark"); keys: "P"; onTriggered: session.toggleBookmark() }
        MenuAction { text: qsTr("Go to time…"); keys: "G"; onTriggered: menu.app.askTime() }
        MenuLine {}
        MenuAction { text: qsTr("Repeat from here"); keys: "["; onTriggered: playback.setLoopStart() }
        MenuAction { text: qsTr("Repeat to here"); keys: "]"; onTriggered: playback.setLoopEnd() }
        MenuAction { text: qsTr("Stop repeating section"); keys: "\\"; onTriggered: playback.clearLoop() }
        MenuLine {}
        MenuAction { text: qsTr("Next frame"); keys: "F"; onTriggered: playback.stepFrame(true) }
        MenuAction { text: qsTr("Previous frame"); keys: "D"; onTriggered: playback.stepFrame(false) }
    }
    MenuLine {}
    PlayerMenu {
        title: qsTr("Video")
        ChoiceMenu {
            title: qsTr("Track")
            choices: menu.app.trackChoices("video", "vid")
        }
        ChoiceMenu {
            title: qsTr("Aspect ratio")
            choices: [[qsTr("Original"), "no", -1], ["16:9", "16:9", 1.7778], ["4:3", "4:3", 1.3333],
                      ["21:9", "21:9", 2.3333], ["1:1", "1:1", 1]].map(ratio => ({
                text: ratio[0],
                checked: ratio[2] < 0 ? (playback.state.video_aspect_override ?? 0) <= 0
                                      : Math.abs((playback.state.video_aspect_override ?? 0) - ratio[2]) < 0.01,
                run: () => playback.set("video-aspect-override", ratio[1])
            }))
        }
        ChoiceMenu {
            title: qsTr("Rotate")
            choices: [0, 90, 180, 270].map(angle => ({
                text: angle + "°",
                checked: (playback.state.video_rotate ?? 0) === angle,
                run: () => playback.set("video-rotate", angle)
            }))
        }
        MenuAction {
            text: qsTr("Crop to fill the window")
            keys: "Ctrl+F"
            checkable: true
            checked: (playback.state.panscan ?? 0) > 0
            onTriggered: menu.app.toggleFill()
        }
        MenuAction {
            text: qsTr("Deinterlace")
            checkable: true
            checked: playback.state.deinterlace === true || playback.state.deinterlace === "yes"
            onTriggered: playback.cycle("deinterlace")
        }
        MenuAction {
            text: qsTr("Hardware decoding")
            keys: "Ctrl+H"
            checkable: true
            checked: menu.app.hardwareWanted
            onTriggered: menu.app.toggleHardware()
        }
        MenuLine {}
        MenuAction { text: qsTr("Save picture"); keys: "Ctrl+E"; enabled: playback.hasVideo; onTriggered: playback.screenshot(true) }
        MenuAction { text: qsTr("Save picture without subtitles"); keys: "Ctrl+Shift+E"; enabled: playback.hasVideo; onTriggered: playback.screenshot(false) }
    }
    PlayerMenu {
        title: qsTr("Audio")
        ChoiceMenu {
            title: qsTr("Track")
            choices: menu.app.trackChoices("audio", "aid")
        }
        ChoiceMenu {
            title: qsTr("Output")
            choices: (playback.state.audio_device_list ?? []).map(device => ({
                text: device.description,
                checked: playback.state.audio_device === device.name,
                run: () => playback.set("audio-device", device.name)
            }))
        }
        MenuAction {
            text: qsTr("Even out loudness")
            keys: "N"
            checkable: true
            checked: playback.normalize
            onTriggered: playback.setNormalize(!playback.normalize)
        }
        MenuAction { text: qsTr("Mute"); keys: "M"; checkable: true; checked: playback.state.mute === true; onTriggered: playback.cycle("mute") }
        MenuAction { text: qsTr("Equalizer…"); onTriggered: menu.app.showControls(1) }
    }
    PlayerMenu {
        title: qsTr("Subtitles")
        MenuAction { text: qsTr("Add file…"); keys: "Alt+O"; enabled: playback.hasMedia; onTriggered: picker.show(FilePicker.AddSubtitle) }
        MenuAction {
            text: qsTr("Show")
            keys: "Alt+H"
            checkable: true
            checked: playback.state.sub_visibility !== false
            onTriggered: playback.cycle("sub-visibility")
        }
        ChoiceMenu {
            title: qsTr("Track")
            choices: menu.app.trackChoices("sub", "sid")
        }
        MenuAction { text: qsTr("Timing and size…"); onTriggered: menu.app.showControls(2) }
    }
    MenuLine {}
    MenuAction { text: qsTr("Playlist"); keys: "F6"; checkable: true; checked: menu.app.playlistOpen; onTriggered: menu.app.playlistOpen = !menu.app.playlistOpen }
    MenuAction { text: qsTr("Control panel"); keys: "F7"; checkable: true; checked: menu.app.controlsOpen; onTriggered: menu.app.controlsOpen = !menu.app.controlsOpen }
    MenuAction { text: qsTr("Media information"); keys: "Tab"; checkable: true; checked: menu.app.infoOpen; onTriggered: menu.app.infoOpen = !menu.app.infoOpen }
    MenuAction { text: qsTr("Full screen"); keys: "Enter"; checkable: true; checked: menu.app.fullscreen; onTriggered: menu.app.toggleFullscreen() }
    MenuLine {}
    PlayerMenu {
        title: qsTr("Preferences")
        MenuAction {
            text: qsTr("Remember positions and recent files")
            checkable: true
            checked: session.rememberHistory
            onTriggered: session.rememberHistory = !session.rememberHistory
        }
        MenuAction { text: qsTr("Clear history and bookmarks"); onTriggered: session.clearHistory() }
        MenuAction { text: qsTr("Keyboard shortcuts"); keys: "F1"; onTriggered: menu.app.helpOpen = true }
    }
    MenuAction { text: qsTr("Quit"); keys: "Ctrl+Q"; onTriggered: menu.app.close() }
}
