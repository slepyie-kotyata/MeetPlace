import QtQuick
import QtQuick.Layouts
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: authAppWindow

    signal loginRequested()

    signal registrationPageRequested()

    property bool isDarkMode: false

    property string demoEmail: "user@example.com"
    property string demoPassword: "Password1!"

    readonly property var currentTokens: authAppWindow.isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    readonly property color dangerColor: currentTokens.colors.dangerColor

    readonly property string enteredEmail: emailField.text.trim().toLowerCase()
    readonly property string enteredPassword: passwordField.text

    readonly property bool isCredentialsValid: enteredEmail === authAppWindow.demoEmail.toLowerCase()
                                               && enteredPassword === authAppWindow.demoPassword

    property bool showAuthError: false

    anchors.fill: parent
    clip: true

    color: currentTokens.colors.backgroundColor
    Behavior on color { ColorAnimation { duration: 200 } }

    Rectangle {
        id: authCard

        anchors.centerIn: parent
        width: Math.min(400, parent.width - 32)
        implicitHeight: cardLayout.implicitHeight + 48
        height: Math.min(implicitHeight, parent.height - 64)

        color: currentTokens.colors.panelColor
        radius: 12
        Behavior on color { ColorAnimation { duration: 200 } }

        ColumnLayout {
            id: cardLayout

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 24
            spacing: 12

            Text {
                id: titleText

                Layout.fillWidth: true
                Layout.bottomMargin: 8

                color: currentTokens.colors.textColor
                font.family: "Inter"
                font.pixelSize: 24
                font.weight: Font.Normal
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Авторизация")
                textFormat: Text.PlainText
            }

            ControlsTextField {
                id: emailField

                Layout.fillWidth: true
                Layout.preferredHeight: 48

                isDarkMode: authAppWindow.isDarkMode

                controlsTextFieldBorderColor: authAppWindow.showAuthError
                                              ? authAppWindow.dangerColor
                                              : currentTokens.colors.borderColor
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

                onTextChanged: authAppWindow.showAuthError = false
            }

            ControlsTextField {
                id: passwordField

                Layout.fillWidth: true
                Layout.preferredHeight: 48

                isDarkMode: authAppWindow.isDarkMode

                echoMode: TextInput.Password
                controlsTextFieldBorderColor: authAppWindow.showAuthError
                                              ? authAppWindow.dangerColor
                                              : currentTokens.colors.borderColor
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

                onTextChanged: authAppWindow.showAuthError = false
            }

            Text {
                id: authErrorText

                visible: authAppWindow.showAuthError
                Layout.fillWidth: true

                color: authAppWindow.dangerColor
                font.family: "Inter"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                text: qsTr("Неверная почта или пароль")
            }

            MainButton_Light {
                id: loginButton

                Layout.fillWidth: true
                Layout.preferredHeight: 41
                Layout.topMargin: 8

                isDarkMode: authAppWindow.isDarkMode
                labelText: "Вход"
                labelX: 137
                labelY: 12.50
                mainButton_LightHeight: height
                mainButton_LightWidth: width
                mainButton_LightColor: currentTokens.colors.primaryColor
                labelColor: currentTokens.colors.textColor

                onClicked: {
                    if (authAppWindow.isCredentialsValid) {
                        authAppWindow.showAuthError = false
                        authAppWindow.loginRequested()
                    } else {
                        authAppWindow.showAuthError = true
                    }
                }
            }

            Text {
                id: registrationLink

                Layout.fillWidth: true
                Layout.topMargin: 4

                text: qsTr("Нет аккаунта? Зарегистрироваться")
                color: currentTokens.colors.primaryColor

                font.family: "Inter"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor

                    onClicked: authAppWindow.registrationPageRequested()
                }
            }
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
        onToggled: authAppWindow.isDarkMode = checked
    }
}