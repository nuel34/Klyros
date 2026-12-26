pragma Singleton
import QtQuick

QtObject {
    readonly property color bar: "#17181b"
    readonly property color panel: "#1d1e22"
    readonly property color raised: "#2a2c31"
    readonly property color border: "#34363c"
    readonly property color text: "#e4e5e8"
    readonly property color dim: "#9698a0"
    readonly property color accent: "#ffc53d"
    readonly property color accentText: "#17181b"

    // Outlines on a 24 by 24 grid.
    readonly property var icons: ({
        play: "M7 4 L20 12 L7 20 Z",
        pause: "M6 4 H10 V20 H6 Z M14 4 H18 V20 H14 Z",
        stop: "M5 5 H19 V19 H5 Z",
        previous: "M5 5 H8 V19 H5 Z M20 5 V19 L9 12 Z",
        next: "M16 5 H19 V19 H16 Z M4 5 L15 12 L4 19 Z",
        open: "M12 4 L20 14 H4 Z M4 17 H20 V20 H4 Z",
        volume: "M3 9 H7 L12 4 V20 L7 15 H3 Z M15 8 L16.5 6.7 A7.5 7.5 0 0 1 16.5 17.3 L15 16 A5.5 5.5 0 0 0 15 8 Z",
        muted: "M3 9 H7 L12 4 V20 L7 15 H3 Z M14.5 9.9 L15.9 8.5 L18 10.6 L20.1 8.5 L21.5 9.9 L19.4 12 L21.5 14.1 L20.1 15.5 L18 13.4 L15.9 15.5 L14.5 14.1 L16.6 12 Z",
        list: "M4 5 H20 V7.5 H4 Z M4 10.75 H20 V13.25 H4 Z M4 16.5 H20 V19 H4 Z",
        tune: "M4 6 H13 V4 H16 V6 H20 V8 H16 V10 H13 V8 H4 Z M4 16 H8 V14 H11 V16 H20 V18 H11 V20 H8 V18 H4 Z",
        fullscreen: "M4 4 H10 V6.5 H6.5 V10 H4 Z M14 4 H20 V10 H17.5 V6.5 H14 Z M4 14 H6.5 V17.5 H10 V20 H4 Z M17.5 14 H20 V20 H14 V17.5 H17.5 Z",
        windowed: "M7.5 4 H10 V10 H4 V7.5 H7.5 Z M14 4 H16.5 V7.5 H20 V10 H14 Z M4 14 H10 V20 H7.5 V16.5 H4 Z M14 14 H20 V16.5 H16.5 V20 H14 Z",
        minimize: "M5 11 H19 V13 H5 Z",
        maximize: "M5 5 H19 V19 H5 Z M7 7 V17 H17 V7 Z",
        close: "M6.4 5 L12 10.6 L17.6 5 L19 6.4 L13.4 12 L19 17.6 L17.6 19 L12 13.4 L6.4 19 L5 17.6 L10.6 12 L5 6.4 Z",
        add: "M11 5 H13 V11 H19 V13 H13 V19 H11 V13 H5 V11 H11 Z",
        shuffle: "M3 6 H7 L16 16 H18 V13.5 L22 17 L18 20.5 V18 H15 L6 8 H3 Z M3 16 H6 L8.5 13.2 L9.9 14.7 L7 18 H3 Z M15 6 H18 V3.5 L22 7 L18 10.5 V8 H16 L13.6 10.7 L12.2 9.2 Z",
        repeat: "M6 7 H16 V4 L21 8.5 L16 13 V10 H8 V12 H5 V8 Z M18 17 H8 V20 L3 15.5 L8 11 V14 H16 V12 H19 V16 Z",
        menu: "M4 6 H20 V8 H4 Z M4 11 H20 V13 H4 Z M4 16 H20 V18 H4 Z"
    })

    function time(seconds) {
        const total = Math.max(0, Math.floor(seconds || 0))
        const pad = n => String(n).padStart(2, "0")
        return pad(Math.floor(total / 3600)) + ":" + pad(Math.floor(total / 60) % 60) + ":" + pad(total % 60)
    }
}
