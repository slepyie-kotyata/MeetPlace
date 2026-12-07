import QtQuick
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsProfile

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal tabSelected(string tab)

    height: 700
    width: 900

    border.color: settingsProfile.currentTokens.colors.borderColor
    border.width: 1
    clip: true
    color: settingsProfile.currentTokens.colors.panelColor
    radius: 12

    LeftNav {
        id: leftNav
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        isDarkMode: settingsProfile.isDarkMode
        currentTab: "profile"
        onTabSelected: function(tab) {
            settingsProfile.tabSelected(tab)
        }
    }

    ThemeSwitch {
        id: themeSwitch

        x: 832
        y: 20

        height: 24
        width: 48

        checked: settingsProfile.isDarkMode
        enabled: true
        indicatorY: 3
        onCheckedChanged: {
            if (settingsProfile.isDarkMode !== checked) {
                settingsProfile.isDarkMode = checked
            }
        }
    }

    Edit_3 {
        id: edit_2

        anchors.left: parent.left
        anchors.leftMargin: 469
        anchors.top: parent.top
        anchors.topMargin: 71

        clip: true
    }

    MainButton_Light {
        id: mainButton_Exit

        x: 278
        y: 220

        width: 177

        labelText: qsTr("Выйти из аккаунта")
        labelColor: settingsProfile.currentTokens.colors.textColor
        labelWidth: 129
    }

    ControlsTextField {
        id: phoneTextField

        x: 277
        y: 160.98

        height: 39.02
        width: 219.47

        controlBackgroundBorderWidth: 1.22
        controlBackgroundRadius: 14.63
        enabled: true
        placeholder: qsTr("Телефон пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 165
        textFontNodeX: 9.75
        textFontNodeY: 10.25
    }

    ControlsTextField {
        id: emailTextField

        x: 277
        y: 110.99

        height: 39.02
        width: 219.47

        controlBackgroundBorderWidth: 1.22
        controlBackgroundRadius: 14.63
        enabled: true
        placeholder: qsTr("Почта пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 147
        textFontNodeX: 9.75
        textFontNodeY: 10.25
    }

    ControlsTextField {
        id: nameTextField

        x: 277
        y: 61

        height: 39.02
        width: 219.47

        controlBackgroundBorderWidth: 1.22
        controlBackgroundRadius: 14.63
        enabled: true
        placeholder: qsTr("Имя пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 134
        textFontNodeX: 9.75
        textFontNodeY: 10.25
    }

    Rectangle {
        id: setHeader

        height: 29
        width: 105

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            id: element

            height: 29
            width: 106

            anchors.left: parent.left
            anchors.top: parent.top

            color: settingsProfile.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Профиль")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
}