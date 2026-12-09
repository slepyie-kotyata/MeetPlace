
import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

T.Button {
    id: controlsButtonCallBar

    enum Status {
        Status_Hovered,
        Status_Pressed,
        Status_Default,
        Status_Disabled
    }

    property Component iconComponent
    property bool isDarkMode: false

    readonly property var currentTokens:
        isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    readonly property int currentStatus:
            !controlsButtonCallBar.enabled
                ? ControlsButtonCallBar.Status.Status_Disabled
            : controlsButtonCallBar.pressed
                ? ControlsButtonCallBar.Status.Status_Pressed
            : controlsButtonCallBar.hovered
                ? ControlsButtonCallBar.Status.Status_Hovered
            : ControlsButtonCallBar.Status.Status_Default

    width: 40
    height: 40

    background: Rectangle {
        id: controlBackground

        radius: width / 2
        border.width: 1
        border.color: controlsButtonCallBar.currentTokens.colors.borderColor
        color: controlsButtonCallBar.currentTokens.colors.backgroundColor

        Behavior on color { ColorAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }
    }

    contentItem: Item {
        Loader {
            id: iconLoader

            width: 18
            height: 18

            anchors.centerIn: parent

            sourceComponent: controlsButtonCallBar.iconComponent
        }
    }

    states: [
            State {
                name: "Status=Default"
                when: controlsButtonCallBar.currentStatus === ControlsButtonCallBar.Status.Status_Default

                PropertyChanges {
                    controlBackground.border.color: controlsButtonCallBar.currentTokens.colors.borderColor
                    controlBackground.color: controlsButtonCallBar.currentTokens.colors.backgroundColor
                }
            },
            State {
                name: "Status=Hovered"
                when: controlsButtonCallBar.currentStatus === ControlsButtonCallBar.Status.Status_Hovered

                PropertyChanges {
                    controlBackground.border.color: controlsButtonCallBar.currentTokens.colors.primaryColor
                    controlBackground.color: controlsButtonCallBar.currentTokens.colors.backgroundColor
                }
            },
            State {
                name: "Status=Pressed"
                when: controlsButtonCallBar.currentStatus === ControlsButtonCallBar.Status.Status_Pressed

                PropertyChanges {
                    controlBackground.border.color: controlsButtonCallBar.currentTokens.colors.primaryColor
                    controlBackground.color: controlsButtonCallBar.currentTokens.colors.borderColor
                }
            },
            State {
                name: "Status=Disabled"
                when: controlsButtonCallBar.currentStatus === ControlsButtonCallBar.Status.Status_Disabled

                PropertyChanges {
                    controlBackground.border.color: controlsButtonCallBar.currentTokens.colors.borderColor
                    controlBackground.color: controlsButtonCallBar.currentTokens.colors.borderColor
                }
            }
        ]
}
