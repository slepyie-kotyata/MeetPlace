import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: user_plus

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    width: 20
    height: 20
    color: "transparent"

    Shape {
        id: icon

        width: 20
        height: 20
        anchors.centerIn: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: "transparent"
            fillRule: ShapePath.WindingFill
            strokeColor: user_plus.currentTokens.colors.textColor
            strokeWidth: 1.67
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M13.3333 15.8333V14.1666C13.3333 13.2826 12.9821 12.4347 12.357 11.8096C11.7319 11.1845 10.884 10.8333 9.99998 10.8333H4.16665C3.28259 10.8333 2.43474 11.1845 1.80962 11.8096C1.1845 12.4347 0.833313 13.2826 0.833313 14.1666V15.8333M16.6666 4.99998V9.99998M19.1666 7.49998H14.1666M10.4166 4.16665C10.4166 6.0076 8.92426 7.49998 7.08331 7.49998C5.24236 7.49998 3.74998 6.0076 3.74998 4.16665C3.74998 2.3257 5.24236 0.833313 7.08331 0.833313C8.92426 0.833313 10.4166 2.3257 10.4166 4.16665Z"
            }
        }
    }
}