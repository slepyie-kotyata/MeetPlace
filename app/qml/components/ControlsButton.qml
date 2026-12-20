import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

T.Button {
    id: controlsButton

    enum Status {
        Status_Default,
        Status_Hovered,
        Status_Pressed,
        Status_Disabled
    }

    property alias controlBackgroundBorderColor: controlBackground.border.color
    property alias controlBackgroundBorderWidth: controlBackground.border.width
    property alias buttonColor: controlBackground.color

    property string iconType: "settings"
    property alias iconSource: iconImage.source

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    readonly property color hoverBorderColor: currentTokens.colors.accentColor

    readonly property int currentStatus:
        !enabled ? ControlsButton.Status.Status_Disabled
        : pressed ? ControlsButton.Status.Status_Pressed
        : hovered ? ControlsButton.Status.Status_Hovered
        : ControlsButton.Status.Status_Default

    height: 40
    width: 40
    enabled: true

    background: Rectangle {
        id: controlBackground

        radius: 4
        color: controlsButton.currentTokens.colors.primaryColor
        border.width: 0
        border.color: controlsButton.currentTokens.colors.primaryColor

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: currentTokens.colors.panelColor
            opacity: controlsButton.currentStatus
                     === ControlsButton.Status.Status_Pressed ? 0.1 : 0.0

        }

    }

    contentItem: Item {
        Loader {
            id: iconLoader

            anchors.centerIn: parent

            source: controlsButton.iconType === "settings"
                ? "Icon_Settings.qml"
                : "Icon_Placeholder.qml"

            onLoaded: {
                if (item && item.hasOwnProperty("isDarkMode"))
                    item.isDarkMode = controlsButton.isDarkMode
            }

            Connections {
                target: controlsButton

                function onIsDarkModeChanged() {
                    if (iconLoader.item && iconLoader.item.hasOwnProperty("isDarkMode"))
                        iconLoader.item.isDarkMode = controlsButton.isDarkMode
                }
            }
        }

        Image {
            id: iconImage
            anchors.centerIn: parent
            width: 24
            height: 24
            fillMode: Image.PreserveAspectFit
            visible: source !== ""
        }
    }

    states: [
            State {
                name: "Status=Default"
                when: controlsButton.currentStatus === ControlsButton.Status.Status_Default

                PropertyChanges {
                    target: controlBackground
                    border.width: 0
                    border.color: controlsButton.currentTokens.colors.primaryColor
                }
            },
            State {
                name: "Status=Hovered"
                when: controlsButton.currentStatus === ControlsButton.Status.Status_Hovered

                PropertyChanges {
                    target: controlBackground
                    border.width: 1
                    border.color: controlsButton.hoverBorderColor
                }
            },
            State {
                name: "Status=Pressed"
                when: controlsButton.currentStatus === ControlsButton.Status.Status_Pressed

                PropertyChanges {
                    target: controlBackground
                    border.width: 1
                    border.color: controlsButton.hoverBorderColor
                }
            },
            State {
                name: "Status=Disabled"
                when: controlsButton.currentStatus === ControlsButton.Status.Status_Disabled

                PropertyChanges {
                    target: controlBackground
                    border.width: 0
                    border.color: controlsButton.currentTokens.colors.borderColor
                    color: controlsButton.currentTokens.colors.borderColor
                }
            }
        ]
}
