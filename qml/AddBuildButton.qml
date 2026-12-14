import QtQuick.Dialogs

FocusButton {
    id: control

    text: "Add build"
    onClicked: dialog.open()

    FileDialog {
        id: dialog
        title: "Choose sludgemu.exe"
        nameFilters: ["sludgemu (*.exe)"]
        onAccepted: Launcher.addBuild(selectedFile)
    }
}
