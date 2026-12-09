import QtQuick
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: videoIcon

    enum State_1 { State_1_Active, State_1_Muted }

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property int _currentState: VideoIcon.State_1.State_1_Active

    width: 20
    height: 20
    clip: true
    color: "transparent"

    Video {
        id: video

        anchors.fill: parent
        clip: true
        isDarkMode: videoIcon.isDarkMode
        currentSize: Video.Size.Size_20
        icon_ShapePath0StrokeColor: videoIcon.currentTokens.colors.greenColor
        icon_ShapePath0StrokeWidth: 1.67
        icon_ShapePath1StrokeColor: videoIcon.currentTokens.colors.greenColor
        icon_ShapePath1StrokeWidth: 1.67
        visible: videoIcon._currentState === VideoIcon.State_1.State_1_Active
    }

    Video_off {
        id: video_off

        anchors.fill: parent
        clip: true
        color: "transparent"
        isDarkMode: videoIcon.isDarkMode
        currentSize: Video_off.Size.Size_48
        icon_ShapePath0StrokeWidth: 1.67
        visible: videoIcon._currentState === VideoIcon.State_1.State_1_Muted
    }
}