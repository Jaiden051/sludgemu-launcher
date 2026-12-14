import QtQuick
import QtQuick.Controls

// A page's contents, scrolled to whatever gets the focus. Children are to be as wide as contentWidth.
ScrollView {
    id: control

    readonly property Item focused: Window.activeFocusItem

    anchors.fill: parent
    anchors.margins: Theme.margin
    anchors.rightMargin: Theme.margin - 12 // for the scroll bar
    contentWidth: availableWidth - 12
    focus: true

    onFocusedChanged: {
        const view = contentItem as Flickable;
        let parent = focused;
        while (parent && parent !== view.contentItem)
            parent = parent.parent;
        if (!parent)
            return;
        const top = focused.mapToItem(view.contentItem, 0, 0).y - 8;
        const bottom = top + focused.height + 16;
        view.contentY = Math.max(0, Math.min(top, Math.max(view.contentY, bottom - view.height)));
    }
}
