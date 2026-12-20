import QtQuick
import MeetPlace.Core 1.0
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsProfile

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal tabSelected(string tab)
    signal logoutRequested()
    signal backRequested()

    anchors.fill: parent

    border.color: settingsProfile.currentTokens.colors.borderColor
    border.width: 1
    clip: true
    color: settingsProfile.currentTokens.colors.panelColor
    radius: 12

    LeftNav {
        id: leftNav

        width: Math.min(255, Math.max(180, settingsProfile.width * 0.32))

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        isDarkMode: settingsProfile.isDarkMode
        currentTab: "profile"

        onTabSelected: function(tab) {
            settingsProfile.tabSelected(tab)
        }

        onBackRequested: settingsProfile.backRequested()
    }

    ThemeSwitch {
        id: themeSwitch

        width: 48
        height: 24

        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20

        checked: settingsProfile.isDarkMode
        onToggled: {
            settingsProfile.isDarkMode = checked
        }
    }

    MainButton_Light {
        id: mainButton_Exit

        anchors.left: emailTextField.left
        anchors.top: emailTextField.bottom
        anchors.topMargin: 20

        width: 177
        height: 41

        mainButton_LightWidth: width
        mainButton_LightHeight: height

        labelX: 24
        labelY: 12.5
        labelWidth: 129

        isDarkMode: settingsProfile.isDarkMode
        mainButton_LightColor: settingsProfile.currentTokens.colors.primaryColor
        labelText: qsTr("Выйти из аккаунта")
        labelColor: settingsProfile.currentTokens.colors.textColor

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

            anchors.left: leftNav.right
            anchors.leftMargin: 22
            anchors.top: setHeader.bottom
            anchors.topMargin: 18

            width: Math.min(300, settingsProfile.width - leftNav.width - 46)
            height: 39

            enabled: false

            placeholder: qsTr("Имя пользователя")
            text: Auth.username
            textFontNodeFontPixelSize: 14
            textFontNodeHeight: 18
            textFontNodeWidth: 134
            textFontNodeY: 10.25
        }

    ControlsTextField {
        id: emailTextField

        anchors.left: nameTextField.left
        anchors.top: nameTextField.bottom
        anchors.topMargin: 10

        width: nameTextField.width
        height: 39

        enabled: false

        placeholder: qsTr("Почта пользователя")
        text: Auth.email
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 147
        textFontNodeY: 10.25
    }

    Rectangle {
        id: setHeader

        height: 29
        width: 150

        anchors.left: leftNav.right
        anchors.leftMargin: 22
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            anchors.fill: parent

            color: settingsProfile.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal

            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignTop

            text: qsTr("Профиль")
            textFormat: Text.PlainText
        }
    }
}
