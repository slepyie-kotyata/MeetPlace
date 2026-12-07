import QtQuick
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsCamera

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
    CameraPreview {
        id: cameraPreview

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 186

        clip: true
        currentProperty_1: CameraPreview.Property_1.Property_1_Default
    }
    Select_Field {
        id: cameraDeviceSelector

        width: 265

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 62

        _currentState: Select_Field.State_1.State_1_Default
        chevron_downIcon_ShapePath0StrokeColor: Tokens.Light_mode.colors.textColor
        currentValue_Type: Select_Field.Value_Type.Value_Type_Default
        description: "Description"
        error: "Error"
        has_Description: false
        has_Error: true
        has_Label: true
        label: "Устройство камеры"
        labelColor: Tokens.Light_mode.colors.textColor
        labelWidth: 266
        open: false
        selectBorderColor: Tokens.Light_mode.colors.subtextColor
        selectColor: Tokens.Light_mode.colors.backgroundColor
        selectWidth: 265
        value: "Выберите камеру"
        valueColor: Tokens.Light_mode.colors.textColor
        valueWidth: 214
    }
    Text {
        id: element

        height: 22
        width: 266

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 148

        color: Tokens.Light_mode.colors.textColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: qsTr("Предпросмотр")
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignTop
        wrapMode: Text.Wrap
    }
    Rectangle {
        id: setHeader

        height: 29
        width: 90

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            id: element_1

            height: 29
            width: 91

            anchors.left: parent.left
            anchors.top: parent.top

            color: Tokens.Light_mode.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Камера")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
}