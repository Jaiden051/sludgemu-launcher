pragma Singleton
import QtQuick

QtObject {
    readonly property color backgroundTop: Launcher.amoled ? "#000000" : "#1B2838"
    readonly property color backgroundBottom: Launcher.amoled ? "#000000" : "#0E141B"
    readonly property color panel: Launcher.amoled ? "#141414" : "#23303D"
    readonly property color panelHover: Launcher.amoled ? "#2C2C2C" : "#2E3F50"
    readonly property color text: "#E6EDF3"
    readonly property color textDim: "#9FB0C0"
    readonly property color accent: "#1A9FFF"
    readonly property color play: "#4C8C1F"
    readonly property color playHover: "#5AA626"
    readonly property color danger: "#FF7B72"
    readonly property color warning: "#E3B341"
    readonly property color focus: "#FFFFFF"
    readonly property int margin: 16
    readonly property int radius: 4
    readonly property int fast: 120 // ms, for what animates
}
