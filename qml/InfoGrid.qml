import QtQuick
import QtQuick.Layouts

// Labelled values in a panel, as [label, value] pairs.
Rectangle {
    id: panel

    property string title
    required property var rows

    implicitHeight: content.implicitHeight + 20
    implicitWidth: content.implicitWidth + 24
    radius: Theme.radius
    color: Theme.panel

    ColumnLayout {
        id: content
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10; leftMargin: 12; rightMargin: 12 }
        spacing: 4

        Text {
            visible: panel.title !== ""
            text: panel.title
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }
        Repeater {
            model: panel.rows
            RowLayout {
                id: row
                required property var modelData
                spacing: 8
                Text {
                    Layout.preferredWidth: 76
                    Layout.alignment: Qt.AlignTop
                    text: row.modelData[0]
                    color: Theme.textDim
                    font.pixelSize: 12
                }
                Text {
                    Layout.fillWidth: true
                    text: row.modelData[1] || "–"
                    textFormat: Text.PlainText
                    color: row.modelData[0] === "Problem" ? Theme.danger : Theme.text
                    font.pixelSize: 12
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
        }
    }
}
