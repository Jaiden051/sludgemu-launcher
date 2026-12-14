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
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    contentItem: Text {
        text: control.text
        textFormat: Text.PlainText
        font: control.font
        color: Theme.text
        opacity: control.enabled ? 1 : 0.45 // not the background's: it may lie on a picture
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: control.hovered || control.down ? control.hover : control.base
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        border.width: control.activeFocus ? 2 : 0
        border.color: Theme.focus
    }
}
