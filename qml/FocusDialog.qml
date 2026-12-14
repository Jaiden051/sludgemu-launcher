import QtQuick
import QtQuick.Controls

// A modal message whose first button has the focus, so Enter answers it.
Dialog {
    id: control

    property alias text: message.text

    anchors.centerIn: parent
    width: Math.min(480, parent.width - 64)
    padding: 14
    modal: true
    onOpened: buttons.itemAt(0).forceActiveFocus()

    contentItem: Text {
        id: message
        textFormat: Text.PlainText
        color: Theme.text
        font.pixelSize: 13
        wrapMode: Text.Wrap
    }
    footer: DialogButtonBox {
        id: buttons
        standardButtons: control.standardButtons
        delegate: FocusButton { base: Theme.backgroundTop }
    }
}
