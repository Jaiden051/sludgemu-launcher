import QtQuick

// A game's splash art behind its page's header, fading into the page.
Rectangle {
    id: hero

    required property var game

    color: Theme.backgroundTop
    clip: true

    Image {
        anchors.fill: parent
        source: hero.game.splash ?? ""
        sourceSize.width: 1920
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        opacity: status === Image.Ready ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 2 * Theme.fast } }
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.2; color: "transparent" }
            GradientStop { position: 1; color: Qt.alpha(Theme.backgroundBottom, 0.9) }
        }
    }
}
