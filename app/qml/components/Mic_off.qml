import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: micOff

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property color iconColor: currentTokens.colors.dangerColor

    width: 20
    height: 20
    color: "transparent"
    clip: true

    Shape {
        id: icon

        width: 20
        height: 20

        anchors.centerIn: parent

        scale: Math.min(
            parent.width / 20,
            parent.height / 20
        )

        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: micOff.iconColor
            strokeWidth: 1.67
            fillColor: "transparent"

            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: "M0.833374 0.833329L19.1667 19.1667M7.50004 7.5V9.99999C7.50047 10.4941 7.64733 10.9771 7.92207 11.3878C8.1968 11.7985 8.58708 12.1186 9.04363 12.3076C9.50017 12.4967 10.0025 12.5462 10.4872 12.4499C10.9718 12.3536 11.4171 12.1158 11.7667 11.7667M12.5 7.78333V3.33333C12.5007 2.71335 12.2709 2.11526 11.8554 1.65516C11.4398 1.19506 10.8681 0.90578 10.2513 0.843473C9.63445 0.781166 9.01647 0.95028 8.5173 1.31799C8.01814 1.68569 7.67341 2.22575 7.55004 2.83333M14.1667 14.125C13.3532 14.9553 12.3101 15.5237 11.1714 15.7572C10.0326 15.9906 8.85007 15.8785 7.77545 15.4352C6.70084 14.992 5.78317 14.2377 5.14018 13.2693C4.49719 12.3009 4.1582 11.1624 4.16671 9.99999V8.33333M15.8334 8.33333V9.99999C15.8331 10.3437 15.8024 10.6867 15.7417 11.025M10 15.8333V19.1667M6.66671 19.1667H13.3334"
            }
        }
    }
}
