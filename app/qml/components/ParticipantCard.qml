import QtQuick
import QtQuick.Shapes
import QtMultimedia
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: participantCard

    enum State_1 { State_1_Default, State_1_Speaking }

    readonly property real referenceWidth: 327
    readonly property real referenceHeight: 172

    readonly property real contentScale: Math.min(
        width / referenceWidth,
        height / referenceHeight
    )

    property bool isDarkMode: false
    property string userName: "Username 1"
    property int _currentState: ParticipantCard.State_1.State_1_Default
    property bool videoVisible: false
    property bool microphoneMuted: false
    readonly property alias videoSink: videoOutput.videoSink

    readonly property var currentTokens:
        isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    implicitWidth: referenceWidth
    implicitHeight: referenceHeight
    width: implicitWidth
    height: implicitHeight

    color: currentTokens.colors.panelColor
    border.color: currentTokens.colors.borderColor
    border.width: Math.max(0.5, contentScale * 0.86)
    radius: Math.min(width, height) * 0.06

    VideoOutput {
        id: videoOutput
        anchors.fill: parent
        anchors.margins: participantCard.border.width
        visible: participantCard.videoVisible
        fillMode: VideoOutput.PreserveAspectCrop
        clip: true
    }

    Item {
        id: contentRoot

        width: participantCard.referenceWidth
        height: participantCard.referenceHeight
        anchors.centerIn: parent
        scale: participantCard.contentScale

        Shape {
            id: _vector

            visible: !participantCard.videoVisible
            width: 108
            height: 108
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -participantCard.referenceHeight * 0.0025
            antialiasing: true
            preferredRendererType: Shape.CurveRenderer


            ShapePath {
                id: _vector_ShapePath0

                fillColor: "transparent"
                fillRule: ShapePath.WindingFill
                strokeColor: participantCard.currentTokens.colors.primaryColor
                strokeWidth: Math.max(1.0, 1.2 * participantCard.contentScale)
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin

                PathSvg {
                    id: _vector_ShapePath0_PathSvg0

                    path: "M82.4972 28.2604C82.4972 43.6305 69.8341 56.0905 54.2133 56.0905C38.5926 56.0905 25.9294 43.6305 25.9294 28.2604C25.9294 12.8902 38.5926 0.430237 54.2133 0.430237C69.8341 0.430237 82.4972 12.8902 82.4972 28.2604ZM107.996 107.996C104.342 96.7857 97.1652 87.0067 87.4992 80.0687C77.8332 73.1306 66.1777 69.3921 54.2132 69.3921C42.2486 69.3921 30.5931 73.1306 20.9271 80.0687C11.2611 87.0067 4.08387 96.7857 0.430267 107.996H107.996Z"
                }
            }
        }

        Rectangle {
            id: username

            readonly property real spacingToMic: 8
            readonly property real maxWidthBeforeMic:
                Math.max(24, micIcon.x - anchors.leftMargin - spacingToMic)

            readonly property real desiredWidth: username_1.implicitWidth + 18

            height: 18
            width: Math.min(desiredWidth, maxWidthBeforeMic)

            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10

            color: participantCard.currentTokens.colors.subtextColor
            radius: height / 2

            Text {
                id: username_1

                anchors.fill: parent
                anchors.leftMargin: 9
                anchors.rightMargin: 9

                color: participantCard.currentTokens.colors.panelColor
                font.family: "Inter"
                font.pixelSize: 10
                font.weight: Font.Normal
                horizontalAlignment: username_1.implicitWidth + 18 < username.maxWidthBeforeMic
                    ? Text.AlignHCenter
                    : Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: participantCard.userName
                textFormat: Text.PlainText
            }
        }

        MicIcon {
            id: micIcon

            width: 18
            height: 18

            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: username.verticalCenter

            currentState: participantCard.microphoneMuted ? MicIcon.State_1.State_1_Muted
                : participantCard._currentState === ParticipantCard.State_1.State_1_Speaking
                ? MicIcon.State_1.State_1_Speaking
                : MicIcon.State_1.State_1_Active

            isDarkMode: participantCard.isDarkMode
            clip: true
        }
    }

    states: [
        State {
            name: "State=Default"
            when: participantCard._currentState === ParticipantCard.State_1.State_1_Default

            PropertyChanges {
                participantCard.border.color: participantCard.currentTokens.colors.borderColor
                participantCard.border.width: Math.max(0.5, participantCard.contentScale * 0.86)
            }
        },
        State {
            name: "State=Speaking"
            when: participantCard._currentState === ParticipantCard.State_1.State_1_Speaking

            PropertyChanges {
                participantCard.border.color: participantCard.currentTokens.colors.primaryColor
                participantCard.border.width: Math.max(1.2, participantCard.contentScale * 1.72)
            }
        }
    ]
}
