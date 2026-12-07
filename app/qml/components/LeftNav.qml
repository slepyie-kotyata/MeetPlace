import QtQuick
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: leftNav

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property string currentTab: "profile"

    signal tabSelected(string tab)

    height: 700
    width: 255

    border.width: 1
    clip: true
    color: leftNav.currentTokens.colors.primaryColor
    radius: 12

    Text {
        id: titleText

        height: 29
        width: 129

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.top: parent.top
        anchors.topMargin: 17

        color: leftNav.currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 24
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        text: qsTr("Настройки")
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignTop
    }

    MainButton_Light {
        id: profileButton

        x: 12
        y: 62
        width: 231

        labelText: qsTr("Профиль")
        labelColor: leftNav.currentTokens.colors.textColor
        labelWidth: 180
        onClicked: {
            leftNav.currentTab = "profile"
            leftNav.tabSelected("profile")
        }
    }

    MainButton_Light {
        id: soundButton

        x: 12
        y: 112
        width: 231

        labelText: qsTr("Звук")
        labelColor: leftNav.currentTokens.colors.textColor
        labelWidth: 180
        onClicked: {
            leftNav.currentTab = "sound"
            leftNav.tabSelected("sound")
        }
    }

    MainButton_Light {
        id: cameraButton

        x: 12
        y: 162
        width: 231

        labelText: qsTr("Камера")
        labelColor: leftNav.currentTokens.colors.textColor
        labelWidth: 180
        onClicked: {
            leftNav.currentTab = "camera"
            leftNav.tabSelected("camera")
        }
    }
}