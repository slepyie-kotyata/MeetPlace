import QtQuick
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: microphoneTestButton

    enum Property_1 { Property_1_Default, Property_1_Active}

    property int currentProperty_1: MicrophoneTestButton.Property_1.Property_1_Default

    height: 40
    width: 177

    clip: true
    color: Tokens.Light_mode.colors.primaryColor
    radius: 4

    Rectangle {
        id: frame_3

        height: 37
        width: 168

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: 0.50
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 0.50

        color: "transparent"
        radius: 4

        Text {
            id: label

            height: 17
            width: 149

            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.top: parent.top
            anchors.topMargin: 10

            color: Tokens.Light_mode.colors.textColor
            font.family: "Inter"
            font.pixelSize: 14
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Проверить микрофон")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignVCenter
        }
    }

    states: [
        State {
            name: "Property 1=Default"
            when: microphoneTestButton.currentProperty_1 === MicrophoneTestButton.Property_1.Property_1_Default
    
            PropertyChanges {
                frame_3.width: 168
                label.text: "Проверить микрофон"
                label.width: 149
            }
        },
        State {
            name: "Property 1=Active"
            when: microphoneTestButton.currentProperty_1 === MicrophoneTestButton.Property_1.Property_1_Active
    
            PropertyChanges {
                frame_3.width: 170
                label.text: "Остановить проверку"
                label.width: 151
            }
        }
    ]
}