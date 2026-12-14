import QtQuick
import QtQuick.Controls

Button {
    id: control

    property color base: Theme.panel
    property color hover: Theme.panelHover

    padding: 6
    leftPadding: 12
    rightPadding: 12
    font.pixelSize: 13
    opacity: enabled ? 1 : 0.45
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    contentItem: Text {
        text: control.text
        textFormat: Text.PlainText
        font: control.font
        color: Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: control.hovered || control.down ? control.hover : control.base
        border.width: control.activeFocus ? 2 : 0
        border.color: Theme.focus
    }
}
