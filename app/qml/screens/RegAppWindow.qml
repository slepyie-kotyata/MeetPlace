import QtQuick
import QtQuick.Layouts
import MeetPlace.Core 1.0
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: regAppWindow

    signal registrationCompleted(string email, string password)
    signal loginPageRequested()

    property bool isDarkMode: false

    anchors.fill: parent
    clip: true

    readonly property var currentTokens: regAppWindow.isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    readonly property color dangerColor: currentTokens.colors.dangerColor
    readonly property color mutedRuleColor: currentTokens.colors.subtextColor
    readonly property color greenColor: currentTokens.colors.greenColor

    readonly property string emailText: emailField.text.trim()
    readonly property string passwordText: passwordField.text
    readonly property string repeatPasswordText: repeatPasswordField.text

    readonly property bool isEmailValid: /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(emailText)

    readonly property bool hasMinLength: passwordText.length >= 8
    readonly property bool hasUpper: /[A-ZА-ЯЁ]/.test(passwordText)
    readonly property bool hasLower: /[a-zа-яё]/.test(passwordText)
    readonly property bool hasDigit: /[0-9]/.test(passwordText)
    readonly property bool hasSpecial: /[^A-Za-zА-Яа-яЁё0-9]/.test(passwordText)
    readonly property bool isPasswordValid: hasMinLength && hasUpper && hasLower && hasDigit && hasSpecial

    readonly property bool isRepeatPasswordValid: repeatPasswordText.length > 0 && repeatPasswordText === passwordText

    property bool emailLeftField: false
    property bool passwordLeftField: false
    property bool repeatLeftField: false
    property bool submitted: false
    property string registrationError: ""

    onEmailTextChanged: registrationError = ""
    onPasswordTextChanged: registrationError = ""
    onRepeatPasswordTextChanged: registrationError = ""

    Connections {
        target: Auth

        function onErrorOccurred(code, message) {
            regAppWindow.registrationError = message
        }
    }

    readonly property bool showEmailError: !isEmailValid && (submitted || (emailLeftField && emailText.length > 0))

    readonly property bool showPasswordRules: !isPasswordValid && (submitted || passwordText.length > 0 || (passwordLeftField && passwordText.length > 0))

    readonly property bool showRepeatError: !isRepeatPasswordValid && (submitted || repeatPasswordText.length > 0)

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
            spacing: 10

            Text {
                id: titleText

                Layout.fillWidth: true
                Layout.bottomMargin: 6

                color: currentTokens.colors.textColor
                font.family: "Inter"
                font.pixelSize: 24
                font.weight: Font.Normal
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Регистрация")
                textFormat: Text.PlainText
            }

            ControlsTextField {
                id: emailField
                readOnly: Auth.busy

                Layout.fillWidth: true
                Layout.preferredHeight: 48

                isDarkMode: regAppWindow.isDarkMode

                controlsTextFieldBorderColor: regAppWindow.showEmailError
                                              ? regAppWindow.dangerColor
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

                onActiveFocusChanged: {
                    if (!activeFocus) {
                        regAppWindow.emailLeftField = true
                    }
                }
            }

            Text {
                id: emailErrorText

                visible: regAppWindow.showEmailError
                Layout.fillWidth: true

                color: regAppWindow.dangerColor
                font.family: "Inter"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                text: emailText.length === 0
                      ? qsTr("Введите почту")
                      : qsTr("Укажите адрес с @ и доменом (например, user@example.com)")
            }

            ControlsTextField {
                id: passwordField
                readOnly: Auth.busy

                Layout.fillWidth: true
                Layout.preferredHeight: 48

                isDarkMode: regAppWindow.isDarkMode

                echoMode: TextInput.Password
                controlsTextFieldHeight: 48
                controlsTextFieldPlaceholder: "Пароль"
                controlsTextFieldWidth: width
                placeholder: "Пароль"
                status_1: ControlsTextField.Status.Status_Default
                textFontNodeFontPixelSize: 14
                textFontNodeHeight: 17
                textFontNodeWidth: 52
                textFontNodeY: 16

                onActiveFocusChanged: {
                    if (!activeFocus) {
                        regAppWindow.passwordLeftField = true
                    }
                }
            }

            Flow {
                id: passwordRulesFlow

                visible: regAppWindow.showPasswordRules
                Layout.fillWidth: true
                Layout.topMargin: 2
                Layout.bottomMargin: 2
                spacing: 4

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.mutedRuleColor
                    text: qsTr("Пароль должен содержать:")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.hasMinLength ? regAppWindow.greenColor : regAppWindow.dangerColor
                    text: qsTr("8 символов,")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.hasUpper ? regAppWindow.greenColor : regAppWindow.dangerColor
                    text: qsTr("заглавную букву,")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.hasLower ? regAppWindow.greenColor : regAppWindow.dangerColor
                    text: qsTr("строчную букву,")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.hasDigit ? regAppWindow.greenColor : regAppWindow.dangerColor
                    text: qsTr("цифру")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.mutedRuleColor
                    text: qsTr("и")
                }

                Text {
                    font.family: "Inter"
                    font.pixelSize: 12
                    color: regAppWindow.hasSpecial ? regAppWindow.greenColor : regAppWindow.dangerColor
                    text: qsTr("спецсимвол")
                }
            }

            ControlsTextField {
                id: repeatPasswordField
                readOnly: Auth.busy

                Layout.fillWidth: true
                Layout.preferredHeight: 48

                isDarkMode: regAppWindow.isDarkMode

                echoMode: TextInput.Password
                controlsTextFieldHeight: 48
                controlsTextFieldPlaceholder: "Повторите пароль"
                controlsTextFieldWidth: width
                placeholder: "Повторите пароль"
                status_1: ControlsTextField.Status.Status_Default
                textFontNodeFontPixelSize: 14
                textFontNodeHeight: 17
                textFontNodeWidth: 120
                textFontNodeY: 16

                onActiveFocusChanged: {
                    if (!activeFocus) {
                        regAppWindow.repeatLeftField = true
                    }
                }
            }

            Text {
                id: repeatPasswordErrorText

                visible: regAppWindow.showRepeatError
                Layout.fillWidth: true

                color: regAppWindow.dangerColor
                font.family: "Inter"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                text: repeatPasswordText.length === 0
                      ? qsTr("Повторите пароль")
                      : qsTr("Пароли не совпадают")
            }

            Text {
                visible: regAppWindow.registrationError.length > 0
                Layout.fillWidth: true

                color: regAppWindow.dangerColor
                font.family: "Inter"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                text: regAppWindow.registrationError
                textFormat: Text.PlainText
            }

            MainButton_Light {
                id: loginButton

                Layout.fillWidth: true
                Layout.preferredHeight: 41
                Layout.topMargin: 8

                isDarkMode: regAppWindow.isDarkMode
                labelText: "Создать аккаунт"
                labelX: 137
                labelY: 12.50
                mainButton_LightHeight: height
                mainButton_LightWidth: width
                mainButton_LightColor: currentTokens.colors.primaryColor
                labelColor: currentTokens.colors.textColor
                enabled: !Auth.busy

                onClicked: {
                    regAppWindow.registrationError = ""
                    regAppWindow.submitted = true
                    if (regAppWindow.isEmailValid && regAppWindow.isPasswordValid && regAppWindow.isRepeatPasswordValid) {
                        regAppWindow.registrationCompleted(regAppWindow.emailText, regAppWindow.passwordText)
                    }
                }
            }

            Text {
                id: loginLink

                Layout.fillWidth: true
                Layout.topMargin: 4

                text: qsTr("Уже есть аккаунт? Войти")
                color: currentTokens.colors.primaryColor

                font.family: "Inter"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    enabled: !Auth.busy

                    onClicked: regAppWindow.loginPageRequested()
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

        checked: regAppWindow.isDarkMode
        onToggled: regAppWindow.isDarkMode = checked
    }
}
