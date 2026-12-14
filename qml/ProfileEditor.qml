pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The current profile's options, variables and arguments, and the command they add up to.
Rectangle {
    id: editor

    readonly property string profileId: Launcher.profileId
    readonly property var profile: Launcher.profiles.count ? Launcher.profiles.get(Launcher.profiles.find(profileId)) : ({})
    readonly property var options: profile.options ?? ({})
    readonly property var env: profile.env ?? []

    function setOption(flag: string, value: var) {
        const changed = Object.assign({}, options);
        if (value)
            changed[flag] = value;
        else
            delete changed[flag];
        Launcher.editProfile(profileId, "options", changed);
    }
    function setVariable(index: int, key: string, value: var) {
        Launcher.editProfile(profileId, "env", env.map((v, i) => i === index ? Object.assign({}, v, { [key]: value }) : v));
    }
    function addVariable(name: string, value: string) {
        Launcher.editProfile(profileId, "env", [...env, { name: name, value: value, enabled: true }]);
    }

    implicitHeight: content.implicitHeight + 20
    radius: Theme.radius
    color: Theme.panel

    component Heading: Text {
        color: Theme.text
        font.pixelSize: 13
        font.bold: true
    }
    component Label: Text {
        color: Theme.textDim
        font.pixelSize: 12
    }
    component Field: TextField {
        Layout.fillWidth: true
        implicitHeight: 28
        font.pixelSize: 12
        selectByMouse: true
        onTextChanged: if (!activeFocus) ensureVisible(0) // the start of a long value, not its end
    }
    component Check: CheckBox {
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

    ColumnLayout {
        id: content
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10; leftMargin: 12; rightMargin: 12 }
        spacing: 10

        RowLayout {
            spacing: 6
            Heading { text: "Profile" }
            Field {
                Layout.fillWidth: false
                Layout.preferredWidth: 220
                text: editor.profile.name ?? ""
                Accessible.name: "Profile name"
                onEditingFinished: Launcher.editProfile(editor.profileId, "name", text)
            }
            Item { Layout.fillWidth: true }
            FocusButton {
                text: "New"
                base: Theme.backgroundTop
                onClicked: Launcher.addProfile()
            }
            FocusButton {
                text: "Duplicate"
                base: Theme.backgroundTop
                onClicked: Launcher.addProfile(editor.profileId)
            }
            FocusButton {
                text: "Delete"
                base: Theme.backgroundTop
                enabled: Launcher.profiles.count > 1
                onClicked: deleteDialog.open()
            }
        }

        RowLayout {
            spacing: 24

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: 6

                Heading { text: "sludgemu options" }
                RowLayout {
                    spacing: 8
                    Repeater {
                        model: [
                            { name: "Console", flag: "--model", values: ["series-x", "series-s"] },
                            { name: "Upscaler", flag: "--upscaler", values: ["fsr", "dlss"] },
                            { name: "Log level", flag: "--log-level", values: ["trace", "debug", "info", "warn", "error"] },
                        ]
                        ColumnLayout {
                            id: choice
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: choice.modelData.name }
                            ComboBox {
                                readonly property var values: ["Default", ...choice.modelData.values]
                                Layout.fillWidth: true
                                implicitHeight: 28
                                font.pixelSize: 12
                                palette.button: Theme.backgroundTop
                                model: values
                                Accessible.name: choice.modelData.name
                                currentIndex: Math.max(0, values.indexOf(editor.options[choice.modelData.flag]))
                                onActivated: index => editor.setOption(choice.modelData.flag, index > 0 ? values[index] : "")
                            }
                        }
                    }
                }
                GridLayout {
                    columns: 2
                    columnSpacing: 8
                    rowSpacing: 2
                    Repeater {
                        model: [
                            { name: "Log the frame rate", flag: "--frame-stats" },
                            { name: "Skip preparing pipelines", flag: "--no-warm-pipelines" },
                            { name: "GPU crash breadcrumbs (DRED)", flag: "--gpu-dred" },
                            { name: "D3D12 debug layer", flag: "--gpu-debug" },
                            { name: "Wait after every GPU submission", flag: "--gpu-serialize" },
                            { name: "Software rendering (WARP)", flag: "--gpu-warp" },
                        ]
                        Check {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: modelData.name
                            checked: editor.options[modelData.flag] === true
                            onToggled: editor.setOption(modelData.flag, checked)
                        }
                    }
                }
                Repeater {
                    model: [
                        { name: "More sludgemu arguments", key: "extraArgs", hint: "--dump-threads-after=30" },
                        { name: "Game arguments", key: "titleArgs", hint: "" },
                        { name: "Working folder", key: "workingDir", hint: "sludgemu's own folder" },
                    ]
                    RowLayout {
                        id: line
                        required property var modelData
                        spacing: 8
                        Label {
                            Layout.preferredWidth: 150
                            text: line.modelData.name
                        }
                        Field {
                            text: editor.profile[line.modelData.key] ?? ""
                            placeholderText: line.modelData.hint
                            Accessible.name: line.modelData.name
                            onEditingFinished: Launcher.editProfile(editor.profileId, line.modelData.key, text)
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: 4

                RowLayout {
                    Heading {
                        Layout.fillWidth: true
                        text: "Environment variables"
                    }
                    FocusButton {
                        id: addButton
                        text: "Add variable"
                        base: Theme.backgroundTop
                        onClicked: variableMenu.popup(addButton, 0, height)

                        Menu {
                            id: variableMenu
                            width: 260
                            Repeater {
                                model: [
                                    ["", ""],
                                    ["SLUDGE_SHADER_CACHE", "0"],
                                    ["SLUDGE_SHADER_DUMP", ""],
                                    ["SLUDGE_TARGET_TILES", "0"],
                                    ["SLUDGE_CAPTURE_FRAMES", ""],
                                    ["SLUDGE_CAPTURE_DIR", ""],
                                    ["SLUDGE_TRACE_TEXTURES", ""],
                                    ["SLUDGE_TRACE_TEXTURES_DUMP", ""],
                                ]
                                MenuItem {
                                    required property var modelData
                                    text: modelData[0] || "Other…"
                                    onTriggered: editor.addVariable(modelData[0], modelData[1])
                                }
                            }
                        }
                    }
                }
                Label {
                    visible: editor.env.length === 0
                    text: "None: the game gets the launcher's own environment."
                }
                Repeater {
                    // By number, so that editing one keeps the fields, and the focus in them.
                    model: editor.env.length
                    RowLayout {
                        id: variable
                        required property int index
                        readonly property var entry: editor.env[index] ?? ({})
                        spacing: 4
                        Check {
                            checked: variable.entry.enabled === true
                            Accessible.name: "Use " + variable.entry.name
                            onToggled: editor.setVariable(variable.index, "enabled", checked)
                        }
                        Field {
                            Layout.preferredWidth: 3
                            text: variable.entry.name ?? ""
                            placeholderText: "Name"
                            opacity: variable.entry.enabled ? 1 : 0.5
                            onEditingFinished: editor.setVariable(variable.index, "name", text)
                        }
                        Field {
                            Layout.preferredWidth: 4
                            text: variable.entry.value ?? ""
                            placeholderText: "Value"
                            opacity: variable.entry.enabled ? 1 : 0.5
                            onEditingFinished: editor.setVariable(variable.index, "value", text)
                        }
                        FocusButton {
                            text: "✕"
                            base: Theme.backgroundTop
                            Accessible.name: "Remove " + variable.entry.name
                            onClicked: Launcher.editProfile(editor.profileId, "env", editor.env.filter((v, i) => i !== variable.index))
                        }
                    }
                }
            }
        }

        RowLayout {
            spacing: 8
            Heading { text: "Command" }
            Text {
                Layout.fillWidth: true
                text: Launcher.planProblem
                textFormat: Text.PlainText
                color: Theme.danger
                font.pixelSize: 12
                elide: Text.ElideRight
            }
            FocusButton {
                text: "Copy for PowerShell"
                base: Theme.backgroundTop
                onClicked: {
                    command.selectAll();
                    command.copy();
                    command.deselect();
                }
            }
        }
        TextEdit {
            id: command
            Layout.fillWidth: true
            text: Launcher.commandLine
            textFormat: TextEdit.PlainText
            readOnly: true
            selectByMouse: true
            color: Theme.textDim
            selectionColor: Theme.accent
            font.family: "Consolas"
            font.pixelSize: 12
            wrapMode: TextEdit.WrapAnywhere
        }
    }

    FocusDialog {
        id: deleteDialog
        parent: Overlay.overlay
        title: "Delete this profile?"
        text: "\"" + (editor.profile.name ?? "") + "\" and its settings are gone for good."
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: Launcher.removeProfile(editor.profileId)
    }
}
