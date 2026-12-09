import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

T.Button {
    enum Status { Status_Default, Status_Hovered, Status_Pressed, Status_Disabled}

    id: buttonRoot

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property alias labelX: label.x
    property alias labelY: label.y
    property alias mainButton_LightHeight: mainButton_Light.height
    property alias mainButton_LightLabelText: buttonRoot.labelText
    property alias mainButton_LightWidth: mainButton_Light.width
    property alias labelColor: label.color
    property alias mainButton_LightColor: mainButton_Light.color
    property alias labelWidth: label.width
    property color hoverBorderColor: buttonRoot.currentTokens.colors.accentColor

    property string labelText: "Button"
    property int status_1: MainButton_Light.Status.Status_Default

    width: 86
    height: 40

    background: Rectangle {
        id: mainButton_Light

        radius: 4
        color: buttonRoot.mainButton_LightColor
        border.width: 0
        border.color: buttonRoot.currentTokens.colors.primaryColor

        Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: buttonRoot.currentTokens.colors.panelColor
                    opacity: buttonRoot.status_1 === MainButton_Light.Status.Status_Pressed ? 0.1 : 0.0
                    Behavior on opacity { NumberAnimation { duration: 100 } }
                }

        Behavior on color { ColorAnimation { duration: 200 } }
        Behavior on border.width { NumberAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }
    }

    contentItem: Item {
        id: buttonRootcontentItem

        Text {
            id: label

            anchors.fill: parent
            height: 17

            color: buttonRoot.labelColor
            font.family: "Inter"
            font.pixelSize: 14

            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: buttonRoot.labelText
            wrapMode: Text.NoWrap

            Behavior on color {
                ColorAnimation { duration: 200 }
            }
        }
    }
    states: [
            State {
                name: "Status=Default"
                when: buttonRoot.status_1 === MainButton_Light.Status.Status_Default
                PropertyChanges {
                                target: mainButton_Light
                                border.width: 0
                                border.color: buttonRoot.currentTokens.colors.primaryColor
                            }
            },
            State {
                name: "Status=Hovered"
                when: buttonRoot.status_1 === MainButton_Light.Status.Status_Hovered
                PropertyChanges {
                    target: mainButton_Light
                    border.width: 1
                    border.color: buttonRoot.hoverBorderColor
                }
            },
            State {
                name: "Status=Pressed"
                when: buttonRoot.status_1 === MainButton_Light.Status.Status_Pressed
                PropertyChanges {
                    target: mainButton_Light
                    border.width: 1
                    border.color: buttonRoot.hoverBorderColor
                }
            },
            State {
                name: "Status=Disabled"
                when: buttonRoot.status_1 === MainButton_Light.Status.Status_Disabled
                PropertyChanges {
                    target: mainButton_Light
                    border.width: 0
                    color: buttonRoot.currentTokens.colors.borderColor
                }
            }
        ]

    Binding {
        target: buttonRoot
        property: "status_1"
        value: !buttonRoot.enabled
            ? MainButton_Light.Status.Status_Disabled
            : buttonRoot.pressed
                ? MainButton_Light.Status.Status_Pressed
                : buttonRoot.hovered
                    ? MainButton_Light.Status.Status_Hovered
                    : MainButton_Light.Status.Status_Default
    }
    }