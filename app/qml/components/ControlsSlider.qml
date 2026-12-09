import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

T.Slider {
    id: controlsSlider

    enum Status { Status_Default, Status_Hovered, Status_Pressed, Status_Disabled}

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property alias grooveHeight: groove.height
    property alias grooveRadius: groove.radius
    property alias grooveWidth: groove.width
    property alias grooveY: groove.y
    property alias handleHeight: handle.height
    property alias handleRadius: handle.radius
    property alias handleWidth: handle.width

    property int currentStatus:
                !controlsSlider.enabled ? ControlsSlider.Status.Status_Disabled
                : controlsSlider.pressed ? ControlsSlider.Status.Status_Pressed
                : controlsSlider.hovered ? ControlsSlider.Status.Status_Hovered
                : ControlsSlider.Status.Status_Default

    width: 128
    height: 12
    enabled: true
    orientation: Qt.Horizontal

    background: Rectangle {
        id: controlBackground
        color: "transparent"
    
        Rectangle {
                    id: groove
                    y: 4
                    width: 128
                    height: 4
                    radius: 4
                    clip: true
                    color: controlsSlider.currentTokens.colors.subtextColor

                    Behavior on color { ColorAnimation { duration: 150 } }

                    Rectangle {
                        id: fill
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: controlsSlider.visualPosition * parent.width
                        radius: parent.radius
                        color: controlsSlider.currentTokens.colors.primaryColor

                        Behavior on color { ColorAnimation { duration: 150 } }
                    }
                }
    }
    handle: Item {
        id: controlHandle
    
        x: controlsSlider.leftPadding + (controlsSlider.orientation === Qt.Horizontal
            ? controlsSlider.visualPosition * (controlsSlider.availableWidth - controlHandle.width)
            : (controlsSlider.availableWidth - controlHandle.width) / 2)
        y: controlsSlider.topPadding + (controlsSlider.orientation === Qt.Vertical
            ? controlsSlider.visualPosition * (controlsSlider.availableHeight - controlHandle.height)
            : (controlsSlider.availableHeight - controlHandle.height) / 2)
    
        implicitHeight: childrenRect.height
        implicitWidth: childrenRect.width
    
        Rectangle {
                    id: handle
                    width: 12
                    height: 12
                    radius: 6
                    clip: true
                    color: controlsSlider.currentTokens.colors.primaryColor

                    Behavior on color { ColorAnimation { duration: 150 } }
                }
    }

    states: [
            State {
                name: "Status=Disabled"
                when: controlsSlider.currentStatus === ControlsSlider.Status.Status_Disabled

                PropertyChanges {
                    groove.color: controlsSlider.currentTokens.colors.borderColor
                    fill.color: controlsSlider.currentTokens.colors.borderColor
                    handle.color: controlsSlider.currentTokens.colors.subtextColor
                }
            }
        ]
}