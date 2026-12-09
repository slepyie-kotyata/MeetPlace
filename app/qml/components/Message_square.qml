import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: message_square

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    width: 20
    height: 20
    color: "transparent"

    Shape {
        id: icon

        height: 15
        width: 15

        anchors.centerIn: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: message_square.currentTokens.colors.panelColor
            fillRule: ShapePath.WindingFill
            strokeColor: message_square.currentTokens.colors.textColor
            strokeWidth: 1.67

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M15.8333 10.8333C15.8333 11.2753 15.6577 11.6993 15.3452 12.0118C15.0326 12.3244 14.6087 12.5 14.1666 12.5H4.16665L0.833313 15.8333V2.49998C0.833313 2.05795 1.00891 1.63403 1.32147 1.32147C1.63403 1.00891 2.05795 0.833313 2.49998 0.833313H14.1666C14.6087 0.833313 15.0326 1.00891 15.3452 1.32147C15.6577 1.63403 15.8333 2.05795 15.8333 2.49998V10.8333Z"
            }
        }
    }
}