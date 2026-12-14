pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window

    width: 1280
    height: 800
    minimumWidth: 900
    minimumHeight: 600
    visible: true
    title: "sludgemu launcher"
    onClosing: contentItem.forceActiveFocus() // ends an edit still in progress, which saves it
    font.pixelSize: 13

    // What the stock controls draw with.
    palette {
        window: Theme.panel
        windowText: Theme.text
        base: Theme.backgroundBottom
        text: Theme.text
        button: Theme.panel
        buttonText: Theme.text
        mid: Theme.panelHover
        midlight: Theme.panelHover
        light: Theme.panelHover
        dark: Theme.textDim
        highlight: Theme.accent
        highlightedText: Theme.text
        placeholderText: Theme.textDim
    }

    background: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.backgroundTop }
            GradientStop { position: 1; color: Theme.backgroundBottom }
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        focus: true
        initialItem: homePage
        pushEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.fast }
            NumberAnimation { property: "x"; from: 40; to: 0; duration: Theme.fast; easing.type: Easing.OutCubic }
        }
        pushExit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
        popEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.fast } }
        popExit: Transition {
            NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast }
            NumberAnimation { property: "x"; to: 40; duration: Theme.fast; easing.type: Easing.OutCubic }
        }
        onCurrentItemChanged: currentItem?.forceActiveFocus()
    }

    Shortcut {
        sequence: "Escape"
        enabled: stack.depth > 1 && !notice.visible
        onActivated: stack.pop()
    }

    Component {
        id: homePage
        HomePage {
            onOpenLogs: stack.push(logsPage)
            onOpenSettings: stack.push(settingsPage)
        }
    }
    Component {
        id: logsPage
        LogsPage { onBack: stack.pop() }
    }
    Component {
        id: settingsPage
        SettingsPage { onBack: stack.pop() }
    }

    FocusDialog {
        id: notice
        title: "sludgemu launcher"
        standardButtons: Dialog.Ok
    }
    Connections {
        target: Launcher
        function onFailed(text) {
            notice.text = text;
            notice.open();
        }
    }
    Component.onCompleted: {
        if (Launcher.loadError !== "") {
            notice.text = Launcher.loadError;
            notice.open();
        }
    }
}
