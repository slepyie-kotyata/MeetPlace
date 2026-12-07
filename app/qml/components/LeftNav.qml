import QtQuick
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: leftNav

    height: 700
    width: 255

    border.color: Tokens.Light_mode.colors.borderColor
    border.width: 1
    clip: true
    color: Tokens.Light_mode.colors.primaryColor
    radius: 12

    Image {
        id: textSettings

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.top: parent.top
        anchors.topMargin: 17

        source: Qt.resolvedUrl("assets/textSettings.png")

        Text {
            id: element

            height: 29
            width: 129

            anchors.left: parent.left
            anchors.top: parent.top

            color: Tokens.Light_mode.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Настройки")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
    MainButton_Light {
        id: profileButton

        x: 12
        y: 62

        width: 231

        labelWidth: 62
        mainButton_LightBorderColor: Tokens.Light_mode.colors.textColor
        mainButton_LightBorderWidth: 1
    }
    MainButton_Light {
        id: soundButton

        x: 12
        y: 112

        width: 231

        labelWidth: 34
        mainButton_LightBorderColor: Tokens.Light_mode.colors.textColor
        mainButton_LightBorderWidth: 1
    }
    MainButton_Light {
        id: cameraButton

        x: 12
        y: 162

        width: 231

        labelWidth: 54
        mainButton_LightBorderColor: Tokens.Light_mode.colors.textColor
        mainButton_LightBorderWidth: 1
    }
}