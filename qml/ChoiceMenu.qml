import QtQuick
import QtQml.Models

// A submenu built from a list of {text, checked, run, keys}.
PlayerMenu {
    id: menu

    property var choices: []

    enabled: choices.length > 0

    Instantiator {
        model: menu.choices
        delegate: MenuAction {
            required property var modelData
            text: modelData.text
            keys: modelData.keys ?? ""
            checkable: modelData.checked !== undefined
            checked: modelData.checked ?? false
            onTriggered: modelData.run()
        }
        onObjectAdded: (index, object) => menu.insertAction(index, object)
        onObjectRemoved: (index, object) => menu.removeAction(object)
    }
}
