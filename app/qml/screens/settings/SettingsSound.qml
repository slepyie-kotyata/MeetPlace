import QtQuick
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsSound

    height: 700
    width: 900

    border.color: Tokens.Light_mode.colors.borderColor
    border.width: 1
    clip: true
    color: Tokens.Light_mode.colors.panelColor
    radius: 12

    ControlsSlider {
        id: outputDeviceVolumeSlider

        x: 282
        y: 372

        height: 24.84
        width: 265

        enabled: true
        grooveHeight: 8.28
        grooveRadius: 8.28
        grooveWidth: 265
        grooveY: 8.28
        handleHeight: 24.84
        handleRadius: 12.42
        handleWidth: 24.84
    }
    Select_Field {
        id: outputDeviceSelector

        width: 265

        anchors.left: parent.left
        anchors.leftMargin: 282
        anchors.top: parent.top
        anchors.topMargin: 275

        _currentState: Select_Field.State_1.State_1_Default
        chevron_downIcon_ShapePath0StrokeColor: Tokens.Light_mode.colors.textColor
        currentValue_Type: Select_Field.Value_Type.Value_Type_Default
        description: "Description"
        error: "Error"
        has_Description: false
        has_Error: true
        has_Label: true
        label: "Динамик"
        labelColor: Tokens.Light_mode.colors.textColor
        labelWidth: 266
        open: false
        selectBorderColor: Tokens.Light_mode.colors.subtextColor
        selectColor: Tokens.Light_mode.colors.backgroundColor
        selectWidth: 265
        value: "Выберите динамик"
        valueColor: Tokens.Light_mode.colors.textColor
        valueWidth: 214
    }
    MicrophoneTestButton {
        id: microphoneTestButton

        anchors.left: parent.left
        anchors.leftMargin: 282
        anchors.top: parent.top
        anchors.topMargin: 208

        clip: true
        currentProperty_1: MicrophoneTestButton.Property_1.Property_1_Active
    }
    ControlsSlider {
        id: microphoneVolumeSlider

        x: 282
        y: 156.58

        height: 24.84
        width: 265

        enabled: true
        grooveHeight: 8.28
        grooveRadius: 8.28
        grooveWidth: 265
        grooveY: 8.28
        handleHeight: 24.84
        handleRadius: 12.42
        handleWidth: 24.84
    }
    Select_Field {
        id: inputDeviceSelector

        width: 265

        anchors.left: parent.left
        anchors.leftMargin: 282
        anchors.top: parent.top
        anchors.topMargin: 60

        _currentState: Select_Field.State_1.State_1_Default
        chevron_downIcon_ShapePath0StrokeColor: Tokens.Light_mode.colors.textColor
        currentValue_Type: Select_Field.Value_Type.Value_Type_Default
        description: "Description"
        error: "Error"
        has_Description: false
        has_Error: true
        has_Label: true
        label: "Микрофон"
        labelColor: Tokens.Light_mode.colors.textColor
        labelWidth: 266
        open: false
        selectBorderColor: Tokens.Light_mode.colors.subtextColor
        selectColor: Tokens.Light_mode.colors.backgroundColor
        selectWidth: 265
        value: "Выберите микрофон"
        valueColor: Tokens.Light_mode.colors.textColor
        valueWidth: 214
    }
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
    Rectangle {
        id: setHeader

        height: 29
        width: 56

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            id: element

            height: 29
            width: 57

            anchors.left: parent.left
            anchors.top: parent.top

            color: Tokens.Light_mode.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Звук")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
}