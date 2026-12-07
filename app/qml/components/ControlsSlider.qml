import QtQuick.Templates as T
import QtQuick
import "../theme/DesignTokens" as Tokens

// F2Qt: QtQuick.Template.Slider
T.Slider {
    id: controlsSlider

    enum Status { Status_Default, Status_Hovered, Status_Pressed, Status_Disabled}

    property alias grooveHeight: groove.height
    property alias grooveRadius: groove.radius
    property alias grooveWidth: groove.width
    property alias grooveY: groove.y
    property alias handleHeight: handle.height
    property alias handleRadius: handle.radius
    property alias handleWidth: handle.width

    property int currentStatus: !controlsSlider.enabled ? ControlsSlider.Status.Status_Disabled
                : controlsSlider.pressed ? ControlsSlider.Status.Status_Pressed
                : controlsSlider.hovered ? ControlsSlider.Status.Status_Hovered
                : ControlsSlider.Status.Status_Default

    height: 12
    width: 128

    enabled: true
    orientation: Qt.Horizontal

    background: Rectangle {
        id: controlBackground
    
        color: "transparent"
    
        Rectangle {
            id: groove
    
            y: 4
    
            height: 4
            width: 128
    
            clip: true
            color: Tokens.Light_mode.colors.subtextColor
            radius: 4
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
    
            height: 12
            width: 12
    
            clip: true
            color: Tokens.Light_mode.colors.primaryColor
            radius: 6
        }
    }

    states: [
        State {
            name: "Status=Default"
            when: controlsSlider.currentStatus === ControlsSlider.Status.Status_Default
    
            PropertyChanges {
                groove.color: Tokens.Light_mode.colors.subtextColor
                handle.color: Tokens.Light_mode.colors.primaryColor
            }
        },
        State {
            name: "Status=Hovered"
            when: controlsSlider.currentStatus === ControlsSlider.Status.Status_Hovered
    
            PropertyChanges {
                groove.color: Tokens.Light_mode.colors.subtextColor
                handle.color: Tokens.Light_mode.colors.primaryColor
            }
        },
        State {
            name: "Status=Pressed"
            when: controlsSlider.currentStatus === ControlsSlider.Status.Status_Pressed
    
            PropertyChanges {
                groove.color: Tokens.Light_mode.colors.subtextColor
                handle.color: Tokens.Light_mode.colors.primaryColor
            }
        },
        State {
            name: "Status=Disabled"
            when: controlsSlider.currentStatus === ControlsSlider.Status.Status_Disabled
    
            PropertyChanges {
                groove.color: "#353535"
                handle.color: "#595959"
            }
        }
    ]
}