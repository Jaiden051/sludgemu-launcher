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
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.2; color: "transparent" }
            GradientStop { position: 1; color: "#E60E141B" }
        }
    }
}
