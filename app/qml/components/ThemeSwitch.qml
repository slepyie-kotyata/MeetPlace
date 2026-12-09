import QtQuick.Templates as T
import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens
import QtQml

T.Switch {
    enum Status { Status_Default, Status_Hovered, Status_Pressed }
    enum Check { Check_Off, Check_On }

    id: switchRoot

    property alias indicatorClip: indicatorShape.clip
    property alias indicatorRotation: indicatorShape.rotation
    property alias indicatorY: switchRootindicator.y
    property alias themeSwitchHeight: themeSwitch.height
    property alias themeSwitchWidth: themeSwitch.width
    property alias themeSwitchColor: themeSwitch.color

    property int check_1: checked ? ThemeSwitch.Check.Check_On : ThemeSwitch.Check.Check_Off
    property int status_1: ThemeSwitch.Status.Status_Default

    width: 48
    height: 24

    background: Rectangle {
        id: themeSwitch

        border.color: "transparent"
        border.width: 0
        color: switchRoot.checked ? Tokens.Dark_mode.colors.primaryColor : Tokens.Light_mode.colors.primaryColor
        radius: height / 2

        Behavior on color { ColorAnimation { duration: 200 } }
        Behavior on border.width { NumberAnimation { duration: 150 } }
    }

    contentItem: Item {
        id: switchRootcontentItem
    }

    indicator: Item {
        id: switchRootindicator

        width: 16
        height: 16
        x: 4
        y: (switchRoot.height - height) / 2

        Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        Shape {
            id: indicatorShape
            anchors.centerIn: parent
            width: 16
            height: 16
            antialiasing: true
            preferredRendererType: Shape.CurveRenderer
            rotation: 0

            property real viewBoxW: 16
            property real viewBoxH: 16

            transform: Scale {
                origin.x: indicatorShape.width / 2
                origin.y: indicatorShape.height / 2
                xScale: indicatorShape.width / indicatorShape.viewBoxW
                yScale: indicatorShape.height / indicatorShape.viewBoxH
            }

            ShapePath {
                id: indicatorPath
                fillColor: "transparent"
                strokeColor: switchRoot.checked ? "#121214" : "#f8f9fa"
                strokeWidth: 1.5
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin

                PathSvg {
                    id: glyphPathSvg
                    path: "M8 11.7V15.4M8 11.7C7 11.7 6.1 11.3 5.4 10.6M8 11.7C9 11.7 9.9 11.3 10.6 10.6M8 0.6V4.3M8 4.3C9 4.3 9.9 4.7 10.6 5.4M8 4.3C7 4.3 6.1 4.7 5.4 5.4M4.3 8H0.6M4.3 8C4.3 9 4.7 10 5.4 10.6M4.3 8C4.3 7 4.7 6 5.4 5.4M15.4 8H11.7M11.7 8C11.7 9 11.3 10 10.6 10.6M11.7 8C11.7 7 11.3 6 10.6 5.4M10.6 10.6L13.2 13.2M2.8 2.8L5.4 5.4M5.4 10.6L2.8 13.2M13.2 2.8L10.6 5.4"
                }
            }
        }
    }

    states: [
        State {
            name: "Off_Default"
            when: !switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Default
            PropertyChanges { target: switchRootindicator; x: 4; scale: 1.0 }
            PropertyChanges { target: themeSwitch; border.width: 0 }
        },
        State {
            name: "On_Default"
            when: switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Default
            PropertyChanges { target: switchRootindicator; x: switchRoot.width - switchRootindicator.width - 4; scale: 1.0 }
            PropertyChanges { target: themeSwitch; border.width: 0 }
        },
        State {
            name: "Off_Hovered"
            when: !switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Hovered
            PropertyChanges { target: switchRootindicator; x: 4; scale: 1.0 }
            PropertyChanges { target: themeSwitch; border.width: 1; border.color: Tokens.Dark_mode.colors.primaryColor }
        },
        State {
            name: "On_Hovered"
            when: switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Hovered
            PropertyChanges { target: switchRootindicator; x: switchRoot.width - switchRootindicator.width - 4; scale: 1.0 }
            PropertyChanges { target: themeSwitch; border.width: 1; border.color: Tokens.Light_mode.colors.primaryColor }
        },
        State {
            name: "Off_Pressed"
            when: !switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Pressed
            PropertyChanges { target: switchRootindicator; x: 4; scale: 0.9 }
            PropertyChanges { target: themeSwitch; border.width: 0 }
        },
        State {
            name: "On_Pressed"
            when: switchRoot.checked && switchRoot.status_1 === ThemeSwitch.Status.Status_Pressed
            PropertyChanges { target: switchRootindicator; x: switchRoot.width - switchRootindicator.width - 4; scale: 0.9 }
            PropertyChanges { target: themeSwitch; border.width: 0 }
        }
    ]

    onCheckedChanged: {
        glyphPathSvg.path = checked
            ? "M10.9 7.8C10.9 12.2 6.2 17.3 0 15.4C0 15.4 1.9 14.6 3.1 13C4.4 11.2 5.6 8.2 4.5 5.1C3.5 1.9 0.3 0.3 0.3 0.3C6.4 -1.3 10.9 3.0 10.9 7.8Z"
            : "M8 11.7V15.4M8 11.7C7 11.7 6.1 11.3 5.4 10.6M8 11.7C9 11.7 9.9 11.3 10.6 10.6M8 0.6V4.3M8 4.3C9 4.3 9.9 4.7 10.6 5.4M8 4.3C7 4.3 6.1 4.7 5.4 5.4M4.3 8H0.6M4.3 8C4.3 9 4.7 10 5.4 10.6M4.3 8C4.3 7 4.7 6 5.4 5.4M15.4 8H11.7M11.7 8C11.7 9 11.3 10 10.6 10.6M11.7 8C11.7 7 11.3 6 10.6 5.4M10.6 10.6L13.2 13.2M2.8 2.8L5.4 5.4M5.4 10.6L2.8 13.2M13.2 2.8L10.6 5.4"
    }

    Binding {
        property: "status_1"
        target: switchRoot
        value: switchRoot.pressed ? ThemeSwitch.Status.Status_Pressed
            : switchRoot.hovered ? ThemeSwitch.Status.Status_Hovered
            : ThemeSwitch.Status.Status_Default
    }
    Binding {
        property: "check_1"
        target: switchRoot
        value: switchRoot.checked ? ThemeSwitch.Check.Check_On
            : ThemeSwitch.Check.Check_Off
    }
}