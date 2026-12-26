import QtQuick
import QtQuick.Controls.Basic

Menu {
    id: menu

    // Fitted to the longest row, since Menu itself keeps one fixed width.
    width: {
        let widest = 190
        for (let i = 0; i < count; ++i)
            widest = Math.max(widest, itemAt(i)?.implicitWidth ?? 0)
        return Math.min(widest, 420) + leftPadding + rightPadding
    }
    margins: 4
    padding: 5
    overlap: 2

    delegate: PlayerMenuItem {}

    background: Rectangle {
        color: Theme.panel
        border.color: Theme.border
        radius: 7
    }
}
