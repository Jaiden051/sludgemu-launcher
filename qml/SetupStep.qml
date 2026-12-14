import QtQuick
import QtQuick.Layouts

// One of the things to choose before the first game: what it is, and its buttons until it is done.
RowLayout {
    id: step

    required property int number
    required property string title
    required property string detail
    required property bool done
    default property alias buttons: buttons.data

    spacing: 12

    Rectangle {
        implicitWidth: 28
        implicitHeight: 28
        radius: 14
        color: step.done ? Theme.play : Theme.backgroundTop
        Text {
            anchors.centerIn: parent
            text: step.done ? "✓" : step.number
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }
    }
    ColumnLayout {
        spacing: 2
        Text {
            text: step.title
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            text: step.detail
            textFormat: Text.PlainText
            color: Theme.textDim
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }
    }
    Row {
        id: buttons
        visible: !step.done
    }
}
