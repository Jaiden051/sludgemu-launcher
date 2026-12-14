pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

FocusScope {
    id: page

    signal back

    component Heading: Text {
        Layout.fillWidth: true
        color: Theme.text
        font.pixelSize: 15
    }

    PageScroll {
        id: scroll

        ColumnLayout {
            width: scroll.contentWidth
            spacing: 4

            RowLayout {
                spacing: 12
                FocusButton {
                    focus: true
                    text: "‹ Back"
                    onClicked: page.back()
                }
                Heading {
                    text: "Settings"
                    font.pixelSize: 20
                    font.bold: true
                }
            }

            RowLayout {
                Layout.topMargin: 12
                Check {
                    text: "AMOLED black theme"
                    font.pixelSize: 13
                    checked: Launcher.amoled
                    onToggled: Launcher.amoled = checked
                }
                Item { Layout.fillWidth: true }
                FocusButton {
                    text: "Create desktop shortcut"
                    onClicked: if (Launcher.createDesktopShortcut()) text = "✓ Shortcut created"
                }
            }

            RowLayout {
                Layout.topMargin: 12
                Heading { text: "sludgemu builds" }
                AddBuildButton {}
            }
            Repeater {
                model: Launcher.builds
                SettingsRow {
                    id: build
                    required property var model
                    Layout.fillWidth: true
                    name: model.name ?? ""
                    path: model.exe ?? ""
                    note: Launcher.fileDate(path)
                    problem: note ? "" : "File not found"
                    renamable: true
                    onRenamed: name => Launcher.renameBuild(build.model.id, name)
                    onRemoved: Launcher.removeBuild(build.model.id)
                }
            }

            Heading {
                Layout.topMargin: 12
                text: "sludgemu data folder"
            }
            TextField {
                id: dataRoot
                Layout.fillWidth: true
                implicitHeight: 30
                text: Launcher.dataRoot
                placeholderText: "Default: %LOCALAPPDATA%\\sludgemu"
                Accessible.name: "sludgemu data folder"
                onEditingFinished: {
                    Launcher.dataRoot = text;
                    text = Qt.binding(() => Launcher.dataRoot); // shows what was accepted
                }
            }
            Text {
                Layout.fillWidth: true
                text: "Where to look for saves and the shader cache. It doesn't move them: sludgemu always uses its own folder."
                color: Theme.textDim
                font.pixelSize: 12
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.topMargin: 12
                Heading { text: Launcher.games.count > 1 ? "Games" : "Game" }
                AddGameButtons {}
            }
            Repeater {
                model: Launcher.games
                SettingsRow {
                    id: game
                    required property var model
                    Layout.fillWidth: true
                    name: model.name ?? ""
                    path: model.path ?? ""
                    note: model.version ?? ""
                    problem: model.problem ? "Can't start" : ""
                    removable: !Launcher.running || Launcher.gameId !== model.id
                    onRemoved: Launcher.removeGame(game.model.id)
                }
            }
        }
    }
}
