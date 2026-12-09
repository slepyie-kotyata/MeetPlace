import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

T.TextField {
    enum Status { Status_Default, Status_Hovered, Status_ActiveFocus, Status_Disabled }

    id: textFieldRoot

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property alias controlBackgroundBorderWidth: controlsTextField.border.width
    property alias controlBackgroundRadius: controlsTextField.radius
    property alias controlsTextFieldBorderColor: controlsTextField.border.color
    property alias controlsTextFieldHeight: controlsTextField.height
    property alias controlsTextFieldPlaceholder: textFieldRoot.placeholder
    property alias controlsTextFieldWidth: controlsTextField.width
    property alias textFontNodeFontPixelSize: textFontNode.font.pixelSize
    property alias textFontNodeHeight: textFontNode.height
    property alias textFontNodeWidth: textFontNode.width
    property alias textFontNodeX: textFontNode.x
    property alias textFontNodeY: textFontNode.y
    property alias textFontNodeColor: textFontNode.color

    property string placeholder: "User Input"
    placeholderText: placeholder
    property int status_1: ControlsTextField.Status.Status_Default

    width: 180
    height: 32

    color: textFieldRoot.currentTokens.colors.textColor
    font: textFontNode.font
    leftPadding: textFontNode.x
    rightPadding: 12
    topPadding: textFontNode.y

    background: Rectangle {
        id: controlsTextField

        radius: 12
        border.width: 1
        border.color: textFieldRoot.currentTokens.colors.borderColor
        color: "transparent"

        Behavior on color { ColorAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }

        Text {
            id: textFontNode

            x: 8
            y: 8

            width: 60
            height: 15

            color: textFieldRoot.currentTokens.colors.subtextColor
            font.family: "Inter"
            font.pixelSize: 12
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: textFieldRoot.placeholder
            verticalAlignment: Text.AlignTop
            visible: textFieldRoot.text === ""
        }
    }

    states: [
        State {
            name: "Status=Default"
            when: textFieldRoot.status_1 === ControlsTextField.Status.Status_Default

            PropertyChanges {
                target: controlsTextField
                border.color: textFieldRoot.currentTokens.colors.borderColor
                color: "transparent"
            }
            PropertyChanges {
                target: textFontNode
                color: textFieldRoot.currentTokens.colors.subtextColor
            }
        },
        State {
            name: "Status=Hovered"
            when: textFieldRoot.status_1 === ControlsTextField.Status.Status_Hovered

            PropertyChanges {
                target: controlsTextField
                border.color: textFieldRoot.currentTokens.colors.subtextColor
                color: "transparent"
            }
            PropertyChanges {
                target: textFontNode
                color: textFieldRoot.currentTokens.colors.subtextColor
            }
        },
        State {
            name: "Status=ActiveFocus"
            when: textFieldRoot.status_1 === ControlsTextField.Status.Status_ActiveFocus

            PropertyChanges {
                target: controlsTextField
                border.color: textFieldRoot.currentTokens.colors.primaryColor
                color: "transparent"
            }
            PropertyChanges {
                target: textFontNode
                color: textFieldRoot.currentTokens.colors.subtextColor
            }
        },
        State {
            name: "Status=Disabled"
            when: textFieldRoot.status_1 === ControlsTextField.Status.Status_Disabled

            PropertyChanges {
                target: controlsTextField
                border.color: textFieldRoot.currentTokens.colors.borderColor
                color: textFieldRoot.currentTokens.colors.backgroundColor
            }
            PropertyChanges {
                target: textFontNode
                color: textFieldRoot.currentTokens.colors.subtextColor
            }
        }
    ]

    Binding {
        target: textFieldRoot
        property: "status_1"
        value: !textFieldRoot.enabled ? ControlsTextField.Status.Status_Disabled
            : textFieldRoot.activeFocus ? ControlsTextField.Status.Status_ActiveFocus
            : textFieldRoot.hovered ? ControlsTextField.Status.Status_Hovered
            : ControlsTextField.Status.Status_Default
    }
}