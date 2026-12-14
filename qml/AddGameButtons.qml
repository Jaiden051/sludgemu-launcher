import QtQuick
import QtQuick.Dialogs

Row {
    spacing: 6

    FocusButton {
        text: "Add game folder"
        onClicked: folderDialog.open()
    }
    FocusButton {
        text: "Add game file"
        onClicked: fileDialog.open()
    }
    FolderDialog {
        id: folderDialog
        title: "Choose the game's folder"
        onAccepted: Launcher.addGame(selectedFolder)
    }
    FileDialog {
        id: fileDialog
        title: "Choose the game's executable or MicrosoftGame.Config"
        nameFilters: ["Games (*.exe *.config)"]
        onAccepted: Launcher.addGame(selectedFile)
    }
}
