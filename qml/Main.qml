import QtQuick
import QtQuick.Controls.Basic
import QtQml.Models

ApplicationWindow {
    id: app

    property bool playlistOpen: session.setting("playlistOpen", false)
    property bool controlsOpen: false
    property bool infoOpen: false
    property bool helpOpen: false
    readonly property bool fullscreen: visibility === Window.FullScreen
    readonly property bool typing: activeFocusItem instanceof TextInput
    readonly property bool popupOpen: menu.visible || prompt.visible || help.visible
    // In full screen the bars show only while the mouse is in use.
    readonly property bool barsShown: !fullscreen || pointer.recent || barHover.hovered || popupOpen || controlsOpen
    readonly property bool hardwareWanted: (playback.state.hwdec ?? "no") !== "no"

    width: session.setting("width", 1100)
    height: session.setting("height", 660)
    minimumWidth: 480
    minimumHeight: 300
    visible: true
    color: "black"
    flags: Qt.Window | Qt.FramelessWindowHint
    title: session.title ? session.title + " - Playfern" : "Playfern"

    onClosing: {
        session.saveSetting("playlistOpen", playlistOpen)
        if (visibility === Window.Windowed) {
            session.saveSetting("width", width)
            session.saveSetting("height", height)
        }
    }

    function say(text) {
        osd.text = text
        osdTimer.restart()
    }
    function toggleFullscreen() { fullscreen ? showNormal() : showFullScreen() }
    function toggleMaximized() { visibility === Window.Maximized || fullscreen ? showNormal() : showMaximized() }
    function openMenu(item, x, y) { menu.popup(item, x, y) }
    function showControls(tab) { controls.tab = tab; controlsOpen = true }
    function toggleFill() { playback.set("panscan", (playback.state.panscan ?? 0) > 0 ? 0 : 1) }
    function toggleHardware() {
        say(hardwareWanted ? qsTr("Software decoding") : qsTr("Hardware decoding"))
        playback.set("hwdec", hardwareWanted ? "no" : "auto-safe")
    }
    function resetPicture() {
        for (const name of ["brightness", "contrast", "saturation", "gamma", "hue", "video-zoom"])
            playback.set(name, 0)
        say(qsTr("Picture reset"))
    }
    function askAddress() {
        prompt.title = qsTr("Open web address")
        prompt.hint = "https://"
        prompt.accept = text => session.openAddress(text)
        prompt.open()
    }
    function askTime() {
        if (!playback.hasMedia)
            return
        prompt.title = qsTr("Go to time")
        prompt.hint = Theme.time(playback.position)
        prompt.accept = text => {
            if (!/^\d+(:\d{1,2}){0,2}$/.test(text.trim()))
                return false
            playback.seek(text.trim().split(":").reduce((total, part) => total * 60 + Number(part), 0))
            return true
        }
        prompt.open()
    }

    function trackChoices(type, property) {
        const tracks = (playback.state.track_list ?? []).filter(track => track.type === type)
        if (tracks.length === 0)
            return []
        const choices = tracks.map(track => ({
            text: [track.id + ".", track.title, track.lang ? "[" + track.lang + "]" : "", track.codec].filter(Boolean).join(" "),
            checked: track.selected === true,
            run: () => playback.set(property, track.id)
        }))
        choices.push({ text: qsTr("Off"), checked: !tracks.some(track => track.selected), run: () => playback.set(property, "no") })
        return choices
    }
    function cycleTrack(type, property, name) {
        const choices = trackChoices(type, property)
        if (choices.length === 0) {
            say(qsTr("No %1").arg(name))
            return
        }
        const next = choices[(choices.findIndex(choice => choice.checked) + 1) % choices.length]
        next.run()
        say(name + ": " + next.text)
    }

    function skip(seconds) {
        if (!playback.hasMedia)
            return
        playback.seekRelative(seconds)
        say((seconds > 0 ? "+" : "−") + Math.abs(seconds) + " s")
    }
    // Changes a value by a step and says what it became.
    function nudge(property, delta, low, high, describe) {
        playback.adjust(property, delta, low, high)
        say(describe(playback.state[property.replace(/-/g, "_")]))
    }
    function volume(delta) { nudge("volume", delta, 0, 150, v => qsTr("Volume %1%").arg(Math.round(v))) }
    function speed(delta) { nudge("speed", delta, 0.25, 4, v => qsTr("Speed %1×").arg(v.toFixed(2))) }
    function picture(property, name, delta) { nudge(property, delta, -100, 100, v => name + " " + v) }
    function subtitleSync(delta) { nudge("sub-delay", delta, -600, 600, v => qsTr("Subtitle sync %1 s").arg(v.toFixed(1))) }
    function audioSync(delta) { nudge("audio-delay", delta, -100, 100, v => qsTr("Audio sync %1 s").arg(v.toFixed(2))) }

    // The one list of shortcuts: it both binds the keys and fills the F1 page.
    readonly property var shortcuts: [
        { keys: ["Space"], label: qsTr("Play or pause"), run: () => playback.togglePause() },
        { keys: ["Return", "Enter"], label: qsTr("Full screen"), run: toggleFullscreen },
        { keys: ["Escape"], label: qsTr("Leave full screen"), run: () => { if (fullscreen) showNormal() } },
        { keys: ["Left"], label: qsTr("Back 5 seconds"), run: () => skip(-5), repeat: true },
        { keys: ["Right"], label: qsTr("Forward 5 seconds"), run: () => skip(5), repeat: true },
        { keys: ["Ctrl+Left"], label: qsTr("Back 30 seconds"), run: () => skip(-30), repeat: true },
        { keys: ["Ctrl+Right"], label: qsTr("Forward 30 seconds"), run: () => skip(30), repeat: true },
        { keys: ["Shift+Left"], label: qsTr("Back 1 minute"), run: () => skip(-60), repeat: true },
        { keys: ["Shift+Right"], label: qsTr("Forward 1 minute"), run: () => skip(60), repeat: true },
        { keys: ["Home"], label: qsTr("Back to the start"), run: () => playback.seek(0) },
        { keys: ["Up"], label: qsTr("Louder"), run: () => volume(5), repeat: true },
        { keys: ["Down"], label: qsTr("Quieter"), run: () => volume(-5), repeat: true },
        { keys: ["M"], label: qsTr("Mute"), run: () => { say(playback.state.mute ? qsTr("Sound on") : qsTr("Muted")); playback.cycle("mute") } },
        { keys: ["PgUp"], label: qsTr("Previous file"), run: () => session.previous() },
        { keys: ["PgDown"], label: qsTr("Next file"), run: () => session.next() },
        { keys: ["Shift+PgUp"], label: qsTr("Previous chapter"), run: () => playback.stepChapter(-1) },
        { keys: ["Shift+PgDown"], label: qsTr("Next chapter"), run: () => playback.stepChapter(1) },
        { keys: ["F"], label: qsTr("Next frame"), run: () => playback.stepFrame(true), repeat: true },
        { keys: ["D"], label: qsTr("Previous frame"), run: () => playback.stepFrame(false), repeat: true },
        { keys: ["C"], label: qsTr("Faster"), run: () => speed(0.1), repeat: true },
        { keys: ["X"], label: qsTr("Slower"), run: () => speed(-0.1), repeat: true },
        { keys: ["Z"], label: qsTr("Normal speed"), run: () => { playback.set("speed", 1); say(qsTr("Speed %1×").arg("1.00")) } },
        { keys: ["["], label: qsTr("Repeat from here"), run: () => { playback.setLoopStart(); say(qsTr("Repeating from %1").arg(Theme.time(playback.position))) } },
        { keys: ["]"], label: qsTr("Repeat to here"), run: () => { playback.setLoopEnd(); say(qsTr("Repeating to %1").arg(Theme.time(playback.position))) } },
        { keys: ["\\"], label: qsTr("Stop repeating section"), run: () => { playback.clearLoop(); say(qsTr("Section repeat off")) } },
        { keys: ["P"], label: qsTr("Add or remove bookmark"), run: () => session.toggleBookmark() },
        { keys: ["G"], label: qsTr("Go to time"), run: askTime },
        { keys: ["A"], label: qsTr("Next audio track"), run: () => cycleTrack("audio", "aid", qsTr("Audio")) },
        { keys: ["N"], label: qsTr("Even out loudness"), run: () => { playback.setNormalize(!playback.normalize); say(playback.normalize ? qsTr("Loudness evened out") : qsTr("Original loudness")) } },
        { keys: ["Shift+,", "<"], label: qsTr("Audio earlier"), run: () => audioSync(-0.05), repeat: true },
        { keys: ["Shift+.", ">"], label: qsTr("Audio later"), run: () => audioSync(0.05), repeat: true },
        { keys: ["L"], label: qsTr("Next subtitle track"), run: () => cycleTrack("sub", "sid", qsTr("Subtitles")) },
        { keys: ["Alt+H"], label: qsTr("Show or hide subtitles"), run: () => { say(playback.state.sub_visibility === false ? qsTr("Subtitles on") : qsTr("Subtitles off")); playback.cycle("sub-visibility") } },
        { keys: ["Alt+O"], label: qsTr("Add subtitle file"), run: () => { if (playback.hasMedia) picker.show(FilePicker.AddSubtitle) } },
        { keys: [","], label: qsTr("Subtitles earlier"), run: () => subtitleSync(-0.5), repeat: true },
        { keys: ["."], label: qsTr("Subtitles later"), run: () => subtitleSync(0.5), repeat: true },
        { keys: ["/"], label: qsTr("Reset subtitle sync"), run: () => { playback.set("sub-delay", 0); say(qsTr("Subtitle sync %1 s").arg("0.0")) } },
        { keys: ["Alt+Up"], label: qsTr("Larger subtitles"), run: () => nudge("sub-scale", 0.1, 0.4, 2.5, v => qsTr("Subtitle size %1%").arg(Math.round(v * 100))), repeat: true },
        { keys: ["Alt+Down"], label: qsTr("Smaller subtitles"), run: () => nudge("sub-scale", -0.1, 0.4, 2.5, v => qsTr("Subtitle size %1%").arg(Math.round(v * 100))), repeat: true },
        { keys: ["W"], label: qsTr("Darker"), run: () => picture("brightness", qsTr("Brightness"), -2), repeat: true },
        { keys: ["E"], label: qsTr("Brighter"), run: () => picture("brightness", qsTr("Brightness"), 2), repeat: true },
        { keys: ["R"], label: qsTr("Less contrast"), run: () => picture("contrast", qsTr("Contrast"), -2), repeat: true },
        { keys: ["T"], label: qsTr("More contrast"), run: () => picture("contrast", qsTr("Contrast"), 2), repeat: true },
        { keys: ["Y"], label: qsTr("Less colour"), run: () => picture("saturation", qsTr("Saturation"), -2), repeat: true },
        { keys: ["U"], label: qsTr("More colour"), run: () => picture("saturation", qsTr("Saturation"), 2), repeat: true },
        { keys: ["Q"], label: qsTr("Reset picture"), run: resetPicture },
        { keys: ["Ctrl+F"], label: qsTr("Crop to fill"), run: toggleFill },
        { keys: ["Ctrl+H"], label: qsTr("Hardware decoding"), run: toggleHardware },
        { keys: ["Ctrl+E"], label: qsTr("Save picture"), run: () => playback.screenshot(true) },
        { keys: ["Ctrl+Shift+E"], label: qsTr("Save picture without subtitles"), run: () => playback.screenshot(false) },
        { keys: ["F3", "Ctrl+O"], label: qsTr("Open files"), run: () => picker.show(FilePicker.OpenMedia) },
        { keys: ["F2"], label: qsTr("Open folder"), run: () => picker.show(FilePicker.OpenFolder) },
        { keys: ["Ctrl+U"], label: qsTr("Open web address"), run: askAddress },
        { keys: ["F4"], label: qsTr("Stop"), run: () => playback.stop() },
        { keys: ["F6"], label: qsTr("Playlist"), run: () => playlistOpen = !playlistOpen },
        { keys: ["F7"], label: qsTr("Control panel"), run: () => controlsOpen = !controlsOpen },
        { keys: ["Tab"], label: qsTr("Media information"), run: () => infoOpen = !infoOpen },
        { keys: ["F1"], label: qsTr("This list"), run: () => helpOpen = true },
        { keys: ["Ctrl+Q"], label: qsTr("Quit"), run: () => close() }
    ]
    Instantiator {
        model: app.shortcuts
        Shortcut {
            required property var modelData
            sequences: modelData.keys
            autoRepeat: modelData.repeat ?? false
            enabled: !app.typing && !app.popupOpen
            onActivated: modelData.run()
        }
    }

    Item {
        id: stage
        anchors.fill: parent

        MpvVideoItem {
            id: video
            anchors {
                fill: parent
                topMargin: app.fullscreen ? 0 : titleBar.height
                bottomMargin: app.fullscreen ? 0 : controlBar.height
                rightMargin: !app.fullscreen && app.playlistOpen ? playlistPanel.width : 0
            }
            controller: playback
        }

        // The surface keeps its last frame after Stop.
        Rectangle { anchors.fill: video; color: "black"; visible: !playback.hasMedia }
        Column {
            anchors.centerIn: video
            visible: !playback.hasMedia
            spacing: 14
            Image {
                objectName: "startLogo"
                anchors.horizontalCenter: parent.horizontalCenter
                source: "playfern.svg"
                sourceSize { width: 112; height: 112 }
                visible: video.height > 240 // A small window has room for the words only.
            }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Playfern"; color: Theme.text; font { pixelSize: 44; bold: true } }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Drop a video here, or press F3 to open one"); color: Theme.dim; font.pixelSize: 13 }
        }

        MouseArea {
            id: pointer
            objectName: "videoArea"

            property bool recent: false
            property point pressedAt

            anchors.fill: video
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
            cursorShape: app.barsShown ? Qt.ArrowCursor : Qt.BlankCursor

            onPositionChanged: mouse => {
                recent = true
                idleTimer.restart()
                // Dragging the picture moves the window, as there is little else to hold.
                if (pressedButtons & Qt.LeftButton && !app.fullscreen
                        && Math.hypot(mouse.x - pressedAt.x, mouse.y - pressedAt.y) > 10) {
                    clickTimer.stop()
                    app.startSystemMove()
                }
            }
            onPressed: mouse => {
                pressedAt = Qt.point(mouse.x, mouse.y)
                app.contentItem.forceActiveFocus() // Leaves the search field.
            }
            onClicked: mouse => {
                if (mouse.button === Qt.RightButton)
                    app.openMenu(pointer, mouse.x, mouse.y)
                else if (mouse.button === Qt.MiddleButton)
                    app.toggleFullscreen()
                else if (Math.hypot(mouse.x - pressedAt.x, mouse.y - pressedAt.y) <= 10)
                    clickTimer.restart()
            }
            onDoubleClicked: mouse => {
                if (mouse.button !== Qt.LeftButton)
                    return
                clickTimer.stop()
                app.toggleFullscreen()
            }
            onWheel: wheel => app.volume(wheel.angleDelta.y > 0 ? 5 : -5)

            Timer { id: idleTimer; interval: 2000; onTriggered: pointer.recent = false }
            // Waits to see whether a second click follows.
            Timer { id: clickTimer; interval: 230; onTriggered: playback.togglePause() }
        }

        Text {
            id: osd
            objectName: "osd"
            anchors { left: video.left; top: video.top; leftMargin: 20; topMargin: app.fullscreen && app.barsShown ? 48 : 16 }
            width: Math.min(implicitWidth, video.width - 40)
            visible: osdTimer.running
            color: "white"
            style: Text.Outline
            styleColor: "#c0000000"
            font { pixelSize: 21; bold: true }
            elide: Text.ElideRight
            textFormat: Text.PlainText
            Timer { id: osdTimer; interval: 1800 }
        }
        Text {
            anchors.centerIn: video
            visible: playback.state.paused_for_cache === true
            text: qsTr("Buffering %1%").arg(playback.state.cache_buffering_state ?? 0)
            color: "white"
            style: Text.Outline
            styleColor: "black"
            font.pixelSize: 18
        }
        InfoOverlay {
            anchors { left: video.left; top: osd.visible ? osd.bottom : osd.top; leftMargin: 16; topMargin: osd.visible ? 8 : 0 }
            visible: app.infoOpen && playback.hasMedia
        }

        DropArea {
            id: drop
            anchors.fill: parent
            onDropped: event => {
                if (!event.hasUrls)
                    return
                if (app.playlistOpen && event.x > playlistPanel.x && playlist.count > 0)
                    session.addUrls(event.urls)
                else
                    session.openUrls(event.urls)
                event.accept()
            }
            Rectangle { anchors.fill: parent; visible: drop.containsDrag; color: "transparent"; border { color: Theme.accent; width: 2 } }
        }

        TitleBar {
            id: titleBar
            app: app
            anchors { left: parent.left; right: parent.right; top: parent.top }
            visible: app.barsShown
        }
        PlaylistPanel {
            id: playlistPanel
            anchors { right: parent.right; top: titleBar.bottom; bottom: controlBar.top }
            visible: app.playlistOpen && app.barsShown
        }
        ControlBar {
            id: controlBar
            app: app
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            visible: app.barsShown
            HoverHandler { id: barHover }
        }
        ControlPanel {
            id: controls
            app: app
            anchors { right: app.playlistOpen ? playlistPanel.left : parent.right; bottom: controlBar.top; margins: 12 }
            visible: app.controlsOpen
        }
    }

    // A frameless window has to offer its own edges for resizing.
    Repeater {
        model: [Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge, Qt.BottomEdge, Qt.RightEdge | Qt.BottomEdge]
        MouseArea {
            required property int modelData
            readonly property bool corner: modelData === (Qt.RightEdge | Qt.BottomEdge)
            readonly property bool sideways: modelData === Qt.LeftEdge || modelData === Qt.RightEdge
            enabled: app.visibility === Window.Windowed
            visible: enabled
            width: corner ? 10 : sideways ? 4 : app.width
            height: corner ? 10 : sideways ? app.height : 4
            x: modelData & Qt.RightEdge ? app.width - width : 0
            y: modelData & Qt.BottomEdge ? app.height - height : 0
            cursorShape: corner ? Qt.SizeFDiagCursor : sideways ? Qt.SizeHorCursor : Qt.SizeVerCursor
            onPressed: app.startSystemResize(modelData)
        }
    }

    MainMenu { id: menu; objectName: "contextMenu"; app: app }
    PromptDialog { id: prompt }
    ShortcutHelp {
        id: help
        objectName: "shortcutHelp"
        entries: app.shortcuts
        visible: app.helpOpen
        onClosed: app.helpOpen = false
    }

    Connections {
        target: session
        function onNotice(text) { app.say(text) }
    }
    Connections {
        target: playback
        function onErrorOccurred(message) { app.say(message) }
        function onScreenshotSaved(path) { app.say(qsTr("Saved %1").arg(path)) }
    }
    Connections {
        target: picker
        function onFailed(message) { app.say(message) }
        function onChosen(purpose, paths) {
            if (purpose === FilePicker.AddMedia)
                session.add(paths)
            else if (purpose === FilePicker.SavePlaylist)
                session.savePlaylist(paths[0])
            else if (purpose === FilePicker.AddSubtitle)
                playback.addSubtitle(paths[0])
            else
                session.open(paths)
        }
    }
}
