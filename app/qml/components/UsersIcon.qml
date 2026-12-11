import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: usersIcon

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
            strokeColor: usersIcon.currentTokens.colors.textColor
            strokeWidth: 1.67
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M14.1666 17.5V15.8333C14.1666 14.9493 13.8155 14.1014 13.1903 13.4763C12.5652 12.8512 11.7174 12.5 10.8333 12.5H4.16665C3.28259 12.5 2.43474 12.8512 1.80962 13.4763C1.1845 14.1014 0.833313 14.9493 0.833313 15.8333V17.5M19.1666 17.5V15.8333C19.1661 15.0948 18.9203 14.3773 18.4678 13.7936C18.0153 13.2099 17.3818 12.793 16.6666 12.6083M13.3333 2.60833C14.0503 2.79192 14.6858 3.20892 15.1397 3.79359C15.5935 4.37827 15.8398 5.09736 15.8398 5.8375C15.8398 6.57764 15.5935 7.29673 15.1397 7.88141C14.6858 8.46608 14.0503 8.88308 13.3333 9.06667M10.8333 5.83333C10.8333 7.67428 9.34093 9.16667 7.49998 9.16667C5.65903 9.16667 4.16665 7.67428 4.16665 5.83333C4.16665 3.99238 5.65903 2.5 7.49998 2.5C9.34093 2.5 10.8333 3.99238 10.8333 5.83333Z"
            }
        }

    }
}