import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A game or build in the settings' lists.
Rectangle {
    id: row

    required property string name
    required property string path
    property string note
    property string problem
    property bool renamable
    property alias removable: removeButton.enabled
    signal renamed(string name)
    signal removed

    implicitHeight: 42
    radius: Theme.radius
    color: Theme.panel

    RowLayout {
        anchors { fill: parent; margins: 6 }
        spacing: 8

        TextField {
            Layout.preferredWidth: 200
            implicitHeight: 30
            visible: row.renamable
            text: row.name
            Accessible.name: "Name"
            onEditingFinished: row.renamed(text)
        }
        Text {
            Layout.preferredWidth: 200
            visible: !row.renamable
            leftPadding: 6
            text: row.name
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 13
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: row.path
            textFormat: Text.PlainText
            color: Theme.textDim
            font.pixelSize: 12
            elide: Text.ElideMiddle
        }
        Text {
            text: row.problem || row.note
            color: row.problem ? Theme.danger : Theme.textDim
            font.pixelSize: 12
        }
        FocusButton {
            id: removeButton
            text: "Remove"
            base: Theme.backgroundTop
            onClicked: row.removed()
        }
    }
}
