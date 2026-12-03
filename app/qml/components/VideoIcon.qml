import QtQuick

Rectangle {
    id: videoIcon

    enum State_1 { State_1_Active, State_1_Muted}

    property int _currentState: VideoIcon.State_1.State_1_Active

    height: 20
    width: 20

    clip: true
    color: "transparent"

    Video {
        id: video

        height: 20
        width: 20

        anchors.fill: parent

        clip: true
        currentSize: Video.Size.Size_20
        icon_ShapePath0StrokeColor: currentTokens.colors.greenColor
        icon_ShapePath0StrokeWidth: 1.67
        icon_ShapePath1StrokeColor: currentTokens.colors.greenColor
        icon_ShapePath1StrokeWidth: 1.67
        visible: true
    }
    Video_off {
        id: video_off

        height: 20
        width: 20

        anchors.fill: parent

        clip: true
        color: "transparent"
        currentSize: Video_off.Size.Size_48
        icon_ShapePath0StrokeWidth: 1.67
    }

    states: [
        State {
            name: "State=Active"
            when: videoIcon._currentState === VideoIcon.State_1.State_1_Active

            PropertyChanges {
                video.visible: true
                video_off.visible: false
            }
        },
        State {
            name: "State=Muted"
            when: videoIcon._currentState === VideoIcon.State_1.State_1_Muted

            PropertyChanges {
                video.visible: false
                video_off.visible: true
            }
        }
    ]
}