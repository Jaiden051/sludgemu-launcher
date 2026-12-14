pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

FocusScope {
    id: page

    signal back

    readonly property var runs: Launcher.logs

    LogModel {
        id: log
        path: page.runs[runBox.currentIndex]?.path ?? ""
        minLevel: levelBox.currentIndex
        search: searchField.text
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 12

        RowLayout {
            spacing: 6
            FocusButton {
                focus: true
                text: "‹ Back"
                onClicked: page.back()
            }
            Text {
                Layout.leftMargin: 6
                Layout.rightMargin: 12
                text: "Logs"
                color: Theme.text
                font.pixelSize: 20
                font.bold: true
            }
            ComboBox {
                id: runBox
                Layout.preferredWidth: 190
                implicitHeight: 30
                textRole: "name"
                model: page.runs
                Accessible.name: "Run"
                // A new run puts itself first.
                onModelChanged: currentIndex = page.runs.length ? 0 : -1
            }
            ComboBox {
                id: levelBox
                Layout.preferredWidth: 150
                implicitHeight: 30
                model: ["Everything", "Debug and up", "Info and up", "Warnings and up", "Errors"]
                Accessible.name: "Level"
            }
            TextField {
                id: searchField
                Layout.fillWidth: true
                implicitHeight: 30
                placeholderText: "Search"
            }
            Text {
                text: log.count + (log.count === 1 ? " line" : " lines")
                color: Theme.textDim
                font.pixelSize: 12
            }
            FocusButton {
                text: "Open file"
                enabled: log.path !== ""
                onClicked: Launcher.open(log.path)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.backgroundBottom
            border.width: list.activeFocus ? 2 : 1
            border.color: list.activeFocus ? Theme.focus : Theme.panel

            ListView {
                id: list

                // Stays at the end until scrolled away from it.
                property bool follow: true

                anchors.fill: parent
                anchors.margins: 8
                clip: true
                activeFocusOnTab: true
                reuseItems: true
                model: log
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                onMovementEnded: follow = atYEnd
                onCountChanged: if (follow) Qt.callLater(positionViewAtEnd)
                onHeightChanged: if (follow) Qt.callLater(positionViewAtEnd)
                Keys.onPressed: event => {
                    const page = { [Qt.Key_Up]: -30, [Qt.Key_Down]: 30, [Qt.Key_PageUp]: -height, [Qt.Key_PageDown]: height }[event.key];
                    if (event.key === Qt.Key_Home)
                        positionViewAtBeginning();
                    else if (event.key === Qt.Key_End)
                        positionViewAtEnd();
                    else if (page)
                        contentY = Math.max(originY, Math.min(contentY + page, originY + contentHeight - height));
                    else
                        return;
                    event.accepted = true;
                    follow = atYEnd;
                }

                delegate: Text {
                    required property string line
                    required property int level
                    width: ListView.view.width - 14
                    text: line
                    textFormat: Text.PlainText
                    color: level >= 4 ? Theme.danger : level === 3 ? Theme.warning : level === 2 ? Theme.text : Theme.textDim
                    font.family: "Consolas"
                    font.pixelSize: 12
                    wrapMode: Text.WrapAnywhere
                }
            }
            Text {
                anchors.centerIn: parent
                visible: log.count === 0
                text: page.runs.length === 0 ? "No runs yet: every Play gets a log here." : "Nothing matches."
                color: Theme.textDim
                font.pixelSize: 13
            }
        }
    }
}
