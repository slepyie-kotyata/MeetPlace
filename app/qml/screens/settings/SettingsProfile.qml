import QtQuick
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsProfile

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal tabSelected(string tab)
    signal logoutRequested()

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

        width: 48
        height: 24

        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20

        check_1: settingsProfile.isDarkMode ? ThemeSwitch.Check.Check_On : ThemeSwitch.Check.Check_Off
        onCheck_1Changed: {
            const dark = (check_1 === ThemeSwitch.Check.Check_On)
            if (settingsProfile.isDarkMode !== dark) {
                settingsProfile.isDarkMode = dark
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

        isDarkMode: settingsProfile.isDarkMode
        mainButton_LightColor: settingsProfile.currentTokens.colors.primaryColor
        labelText: qsTr("Выйти из аккаунта")
        labelColor: settingsProfile.currentTokens.colors.textColor
        labelWidth: 129

        Rectangle {
            anchors.fill: parent
            z: -1
            radius: 4
            color: settingsProfile.currentTokens.colors.primaryColor
            border.width: 0
        }

        onClicked: settingsProfile.logoutRequested()
    }

    ControlsTextField {
        id: nameTextField

        x: 277
        y: 61

        height: 39.02
        width: 219.47

        enabled: true
        placeholder: qsTr("Имя пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 134
        textFontNodeY: 10.25
    }

    ControlsTextField {
        id: emailTextField

        x: 277
        y: 110.99

        height: 39.02
        width: 219.47

        enabled: true
        placeholder: qsTr("Почта пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 147
        textFontNodeY: 10.25
    }

    ControlsTextField {
        id: phoneTextField

        x: 277
        y: 160.98

        height: 39.02
        width: 219.47

        enabled: true
        placeholder: qsTr("Телефон пользователя")
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 165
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