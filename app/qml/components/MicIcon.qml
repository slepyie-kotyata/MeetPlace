
import QtQuick
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: micIcon

    enum State_1 {
        State_1_Active,
        State_1_Speaking,
        State_1_Muted
    }

    property int currentState: MicIcon.State_1.State_1_Active
    property bool isDarkMode: false

    readonly property var currentTokens:
        isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    readonly property color activeColor: currentTokens.colors.textColor
    readonly property color speakingColor: currentTokens.colors.greenColor
    readonly property color mutedColor: currentTokens.colors.dangerColor

    width: 20
    height: 20
    color: "transparent"
    clip: true

    Mic {
            anchors.fill: parent
            isDarkMode: micIcon.isDarkMode

            iconColor: micIcon.currentState === MicIcon.State_1.State_1_Speaking
                       ? micIcon.speakingColor
                       : micIcon.activeColor

            visible: micIcon.currentState !== MicIcon.State_1.State_1_Muted
        }

        Mic_off {
            anchors.fill: parent
            isDarkMode: micIcon.isDarkMode

            iconColor: micIcon.mutedColor

            visible: micIcon.currentState === MicIcon.State_1.State_1_Muted
        }
}
