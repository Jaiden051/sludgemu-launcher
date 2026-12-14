import QtQuick
import QtQuick.Controls

// A modal message. Its last button has the focus: where there is a Cancel, that is it.
Dialog {
    id: control

    property alias text: message.text

    anchors.centerIn: parent
    width: 480
    padding: 14
    modal: true
    onOpened: buttons.itemAt(buttons.count - 1).forceActiveFocus()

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
