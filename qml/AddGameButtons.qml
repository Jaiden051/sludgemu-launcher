import QtQuick
import QtQuick.Dialogs

FocusScope {
    implicitWidth: row.implicitWidth
    implicitHeight: row.implicitHeight

    Row {
        id: row
        spacing: 6
        FocusButton {
            focus: true
            text: "Add game folder"
            onClicked: folderDialog.open()
        }
        FocusButton {
            text: "Add game file"
            onClicked: fileDialog.open()
        }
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
