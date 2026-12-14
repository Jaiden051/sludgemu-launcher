import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

FocusScope {
    id: page

    signal openSettings

    // Empty objects when there is none. The counts make these follow every change to the lists.
    readonly property var game: Launcher.games.count ? Launcher.games.get(Launcher.games.find(Launcher.gameId)) : ({})
    readonly property var build: Launcher.builds.count ? Launcher.builds.get(Launcher.builds.find(Launcher.buildId)) : ({})
    readonly property bool hasGame: game.id !== undefined
    readonly property bool hasBuild: build.id !== undefined

    // Crashes exit with an NTSTATUS, known by its hexadecimal form.
    function exitCode(run: var): string {
        if (!run)
            return "";
        return run.exitCode > 0xFFFF ? "0x" + run.exitCode.toString(16).toUpperCase() : String(run.exitCode);
    }

    component Label: Text {
        color: Theme.textDim
        font.pixelSize: 13
    }
    component ListBox: ComboBox {
        Layout.preferredWidth: 180
        implicitHeight: 30
        textRole: "name"
        valueRole: "id"
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: Theme.margin
        anchors.rightMargin: Theme.margin - gutter
        contentWidth: availableWidth
        focus: true

        readonly property int gutter: 12 // for the scroll bar

        ColumnLayout {
            width: scroll.availableWidth - scroll.gutter
            spacing: 12

            Hero {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(110, page.height * 0.16)
                radius: Theme.radius
                game: page.game

                FocusButton {
                    anchors { right: parent.right; top: parent.top; margins: 12 }
                    text: "Settings"
                    onClicked: page.openSettings()
                }
                Text {
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
                    text: page.game.name ?? "sludgemu launcher"
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 28
                    font.bold: true
                    elide: Text.ElideRight
                }
            }

            RowLayout {
                spacing: 6
                visible: page.hasGame && page.hasBuild
                FocusButton {
                    focus: true
                    text: Launcher.running ? "● Running" : "▶ Play"
                    enabled: !Launcher.running
                    base: Theme.play
                    hover: Theme.playHover
                    font.pixelSize: 15
                    font.bold: true
                    leftPadding: 24
                    rightPadding: 24
                    onClicked: Launcher.play()
                }
                Label {
                    Layout.leftMargin: 10
                    text: "Build"
                }
                ListBox {
                    model: Launcher.builds
                    currentIndex: Launcher.builds.count ? Launcher.builds.find(Launcher.buildId) : -1
                    onActivated: Launcher.buildId = currentValue
                }
                Label {
                    Layout.leftMargin: 10
                    text: "Profile"
                }
                ListBox {
                    model: Launcher.profiles
                    currentIndex: Launcher.profiles.count ? Launcher.profiles.find(Launcher.profileId) : -1
                    onActivated: Launcher.profileId = currentValue
                }
                Label {
                    Layout.leftMargin: 10
                    visible: gameBox.visible
                    text: "Game"
                }
                ListBox {
                    id: gameBox
                    visible: Launcher.games.count > 1
                    enabled: !Launcher.running
                    model: Launcher.games
                    currentIndex: Launcher.games.count ? Launcher.games.find(Launcher.gameId) : -1
                    onActivated: Launcher.gameId = currentValue
                }
            }

            // What is still missing before anything can be played.
            RowLayout {
                visible: !page.hasBuild
                spacing: 12
                AddBuildButton {
                    text: "Choose sludgemu.exe"
                    base: Theme.play
                    hover: Theme.playHover
                }
                Label { text: "The sludgemu that runs the game." }
            }
            RowLayout {
                visible: !page.hasGame
                spacing: 12
                AddGameButtons {}
                Label { text: "The game's folder, or its executable or MicrosoftGame.Config." }
            }

            RowLayout {
                Layout.fillHeight: false
                visible: page.hasGame
                spacing: 12
                InfoGrid {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    title: "Game"
                    rows: [
                        ...(page.game.problem ? [["Problem", page.game.problem]] : []),
                        ["Publisher", page.game.publisher],
                        ["Version", page.game.version],
                        ["Title ID", page.game.titleId],
                        ["Store ID", page.game.storeId],
                        ["Executable", page.game.executable],
                        ["Folder", page.game.folder],
                    ]
                }
                InfoGrid {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    title: "Launch"
                    rows: [
                        ["Status", Launcher.running ? "Running" : "Not running"],
                        ["Last run", page.game.lastRun ? new Date(page.game.lastRun.at).toLocaleString(Qt.locale(), Locale.ShortFormat) : "Never"],
                        ["Exit code", page.exitCode(page.game.lastRun)],
                        ["Build", page.build.name],
                        ["Build date", page.hasBuild ? Launcher.fileDate(page.build.exe) || "File not found" : ""],
                        ["sludgemu", page.build.exe],
                    ]
                }
            }

            ProfileEditor {
                Layout.fillWidth: true
                visible: page.hasGame && page.hasBuild
            }
        }
    }
}
