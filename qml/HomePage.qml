import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

FocusScope {
    id: page

    signal openLogs
    signal openSettings

    // Empty objects when there is none. The counts make these follow every change to the lists.
    readonly property var game: Launcher.games.count ? Launcher.games.get(Launcher.games.find(Launcher.gameId)) : ({})
    readonly property var build: Launcher.builds.count ? Launcher.builds.get(Launcher.builds.find(Launcher.buildId)) : ({})
    readonly property bool hasGame: game.id !== undefined
    readonly property bool hasBuild: build.id !== undefined
    readonly property bool ready: hasGame && hasBuild

    // On the next thing to do.
    function focusNext() {
        const next = ready ? playButton : hasBuild ? addGame : addBuild;
        next.forceActiveFocus(Qt.TabFocusReason);
    }
    Component.onCompleted: focusNext()
    onReadyChanged: if (StackView.status === StackView.Active) focusNext()
    onHasBuildChanged: if (StackView.status === StackView.Active) focusNext()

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
        required property string name
        Accessible.name: name
        Layout.preferredWidth: 180
        implicitHeight: 30
        textRole: "name"
        valueRole: "id"
    }

    PageScroll {
        id: scroll

        ColumnLayout {
            width: scroll.contentWidth
            spacing: 12

            Hero {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(110, page.height * 0.16)
                radius: Theme.radius
                game: page.game

                Row {
                    anchors { right: parent.right; top: parent.top; margins: 12 }
                    spacing: 6
                    FocusButton {
                        visible: page.hasGame
                        text: "Logs"
                        onClicked: page.openLogs()
                    }
                    FocusButton {
                        visible: page.hasGame
                        text: "Open save data"
                        onClicked: Launcher.open(Launcher.titleDir + "\\saves")
                    }
                    FocusButton {
                        visible: page.hasGame
                        text: "Open game folder"
                        onClicked: Launcher.open(page.game.folder)
                    }
                    FocusButton {
                        visible: page.hasGame
                        text: "Purge shader cache"
                        enabled: !Launcher.running
                        onClicked: purgeDialog.open()
                    }
                    FocusButton {
                        text: "Settings"
                        onClicked: page.openSettings()
                    }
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
                visible: page.ready
                FocusButton {
                    id: playButton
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
                    name: "Build"
                    model: Launcher.builds
                    currentIndex: Launcher.builds.count ? Launcher.builds.find(Launcher.buildId) : -1
                    onActivated: Launcher.buildId = currentValue
                }
                Label {
                    Layout.leftMargin: 10
                    text: "Profile"
                }
                ListBox {
                    name: "Profile"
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
                    name: "Game"
                    visible: Launcher.games.count > 1
                    enabled: !Launcher.running
                    model: Launcher.games
                    currentIndex: Launcher.games.count ? Launcher.games.find(Launcher.gameId) : -1
                    onActivated: Launcher.gameId = currentValue
                }
            }

            Rectangle {
                Layout.fillWidth: true
                visible: !page.ready
                implicitHeight: setup.implicitHeight + 24
                radius: Theme.radius
                color: Theme.panel
                ColumnLayout {
                    id: setup
                    anchors { fill: parent; margins: 12 }
                    spacing: 12
                    Text {
                        text: "Two things to choose before playing"
                        color: Theme.text
                        font.pixelSize: 15
                        font.bold: true
                    }
                    SetupStep {
                        number: 1
                        title: "sludgemu"
                        detail: page.build.exe ?? "The sludgemu.exe that runs the game. More builds can be added in Settings."
                        done: page.hasBuild
                        AddBuildButton {
                            id: addBuild
                            text: "Choose sludgemu.exe"
                            base: Theme.play
                            hover: Theme.playHover
                        }
                    }
                    SetupStep {
                        number: 2
                        title: "Game"
                        detail: page.game.folder ?? "Its folder, or its executable or MicrosoftGame.Config. Nothing in there is changed."
                        done: page.hasGame
                        AddGameButtons { id: addGame }
                    }
                }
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
                        ["Data folder", Launcher.titleDir],
                    ]
                }
            }

            ProfileEditor {
                Layout.fillWidth: true
                visible: page.ready
            }
        }
    }

    FocusDialog {
        id: purgeDialog
        title: "Purge the shader cache?"
        text: "This deletes " + Launcher.titleDir + "\\shader_cache\n\n"
            + (page.game.titleId ? "" : "This game has no title ID, so it shares that cache with every other game without one.\n\n")
            + "The recorded pipelines go too: expect stutter and skipped drawing in the next run while shaders are translated again. Saves are kept."
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: Launcher.purgeShaderCache()
    }
    FocusDialog {
        id: purgedDialog
        title: "Shader cache purged"
        text: "The next run starts with an empty cache. The old files are being deleted in the background."
        standardButtons: Dialog.Ok
    }
    Connections {
        target: Launcher
        function onPurged() {
            purgedDialog.open();
        }
    }
}
