import QtQuick
import QtQuick.Layouts
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: authAppWindow

    signal loginRequested()

    property bool isDarkMode: false

    anchors.fill: parent

    clip: true

    readonly property var currentTokens: authAppWindow.isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    color: currentTokens.colors.backgroundColor

    Behavior on color { ColorAnimation { duration: 200 } }

    Rectangle {
        id: authCard

        anchors.centerIn: parent

        width: Math.min(400, parent.width - 32)
        height: Math.min(302, parent.height - 80)

        color: currentTokens.colors.panelColor
        radius: 12

        Behavior on color { ColorAnimation { duration: 200 } }

        MainButton_Light {
            id: loginButton
            isDarkMode: authAppWindow.isDarkMode

            x: 24
            y: parent.height - 24 - height

            height: 41
            width: parent.width - 48

            labelText: "Вход"
            labelX: 137
            labelY: 12.50
            mainButton_LightHeight: height
            mainButton_LightWidth: width
            mainButton_LightColor: currentTokens.colors.primaryColor
            labelColor: currentTokens.colors.textColor

            onClicked: authAppWindow.loginRequested()

        }
        ControlsTextField {
            id: controlsTextField

            x: 24
            y: 86

            height: 48
            width: parent.width - 48

            controlsTextFieldBorderColor: currentTokens.colors.borderColor
            controlsTextFieldHeight: 48
            controlsTextFieldPlaceholder: "Почта"
            controlsTextFieldWidth: width
            placeholder: "Почта"
            status_1: ControlsTextField.Status.Status_Default
            textFontNodeColor: currentTokens.colors.subtextColor
            textFontNodeFontPixelSize: 14
            textFontNodeHeight: 17
            textFontNodeWidth: 42
            textFontNodeY: 16
        }
        ControlsTextField {
            id: controlsTextField_1

            x: 24
            y: 156

            height: 48
            width: parent.width - 48

            controlsTextFieldBorderColor: currentTokens.colors.borderColor
            controlsTextFieldHeight: 48
            controlsTextFieldPlaceholder: "Пароль"
            controlsTextFieldWidth: width
            placeholder: "Пароль"
            status_1: ControlsTextField.Status.Status_Default
            textFontNodeColor: currentTokens.colors.subtextColor
            textFontNodeFontPixelSize: 14
            textFontNodeHeight: 17
            textFontNodeWidth: 52
            textFontNodeY: 16
        }
        Text {
            id: titleText

            width: parent.width - 48
            height: 29

            x: (parent.width - width) / 2
            y: 35

            color: currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Авторизация")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
    ThemeSwitch {
            id: themeSwitch

            height: 24
            width: 48

            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: Math.min(24, parent.height * 0.05)
            anchors.rightMargin: Math.min(24, parent.width * 0.05)

            checked: authAppWindow.isDarkMode

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    authAppWindow.isDarkMode = !authAppWindow.isDarkMode
                }
            }
        }
}