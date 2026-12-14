import QtQuick
import QtQuick.Controls

CheckBox {
    id: check
    padding: 2
    font.pixelSize: 12
    indicator: Rectangle {
        x: check.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 18
        implicitHeight: 18
        radius: 3
        color: check.checked ? Theme.accent : Theme.backgroundBottom
        border.width: check.activeFocus ? 2 : 1
        border.color: check.activeFocus ? Theme.focus : Theme.panelHover
        Text {
            anchors.centerIn: parent
            visible: check.checked
            text: "✓"
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }
    }
}
