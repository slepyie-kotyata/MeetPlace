import QtQuick
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsProfile

    height: 700
    width: 900

    border.color: Tokens.Light_mode.colors.borderColor
    border.width: 1
    clip: true
    color: Tokens.Light_mode.colors.panelColor
    radius: 12

    ThemeSwitch {
        id: themeSwitch

        x: 832
        y: 20

        height: 24
        width: 48

        checked: false
        enabled: true
        indicatorY: 3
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

        labelWidth: 129
    }
    ControlsTextField {
        id: nameTextField

        x: 277
        y: 160.98

        height: 39.02
        width: 219.47

        controlBackgroundBorderWidth: 1.22
        controlBackgroundRadius: 14.63
        enabled: true
        placeholder: "Телефон пользователя"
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
        placeholder: "Почта пользователя"
        textFontNodeFontPixelSize: 14
        textFontNodeHeight: 18
        textFontNodeWidth: 147
        textFontNodeX: 9.75
        textFontNodeY: 10.25
    }
    ControlsTextField {
        id: phoneTextField

        x: 277
        y: 61

        height: 39.02
        width: 219.47

        controlBackgroundBorderWidth: 1.22
        controlBackgroundRadius: 14.63
        enabled: true
        placeholder: "Имя пользователя"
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

            color: Tokens.Light_mode.colors.textColor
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