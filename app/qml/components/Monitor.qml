import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: monitor

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth

    width: 20
    height: 20
    color: "transparent"

    Shape {
            id: icon

            width: 20
            height: 20
            anchors.centerIn: parent
            scale: Math.min(parent.width / 20, parent.height / 20)
            antialiasing: true
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                id: icon_ShapePath0

                fillColor: "transparent"
                fillRule: ShapePath.WindingFill
                strokeColor: monitor.currentTokens.colors.greenColor
                strokeWidth: 1.67
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0
                path: "M6.66663 17.5H13.3333M9.99996 14.1667V17.5M6.5 6L13.5 11M13.5 6L6.5 11M3.33329 2.5H16.6666C17.5871 2.5 18.3333 3.24619 18.3333 4.16667V12.5C18.3333 13.4205 17.5871 14.1667 16.6666 14.1667H3.33329C2.41282 14.1667 1.66663 13.4205 1.66663 12.5V4.16667C1.66663 3.24619 2.41282 2.5 3.33329 2.5Z"

                }
        }
    }
}