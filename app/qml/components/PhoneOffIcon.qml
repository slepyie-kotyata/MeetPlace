import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: phoneOffIcon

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
            strokeColor: phoneOffIcon.currentTokens.colors.dangerColor
            strokeWidth: 1.67
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M8.94167 11.1333C9.78738 11.9798 10.7432 12.7086 11.7833 13.3L12.8417 12.2417C13.0682 12.0176 13.3543 11.8632 13.6659 11.7967C13.9776 11.7303 14.3017 11.7545 14.6 11.8667C15.3561 12.1488 16.1416 12.3445 16.9417 12.45C17.3421 12.5066 17.7083 12.7069 17.9721 13.0135C18.2358 13.3202 18.379 13.7122 18.375 14.1167V16.6167C18.3759 16.8488 18.3284 17.0785 18.2354 17.2911C18.1424 17.5038 18.0061 17.6947 17.8351 17.8516C17.664 18.0085 17.4621 18.1279 17.2423 18.2023C17.0224 18.2766 16.7895 18.3042 16.5583 18.2833C13.994 18.0047 11.5308 17.1285 9.36667 15.725C8.36272 15.0875 7.43211 14.3414 6.59167 13.5M4.36667 10.7167C2.96321 8.5525 2.08697 6.0893 1.80833 3.525C1.78751 3.29456 1.8149 3.0623 1.88875 2.84302C1.9626 2.62374 2.08131 2.42224 2.2373 2.25135C2.3933 2.08046 2.58317 1.94392 2.79483 1.85044C3.00648 1.75695 3.23528 1.70855 3.46667 1.70833H5.96667C6.37109 1.70435 6.76316 1.84757 7.0698 2.11128C7.37644 2.37499 7.57673 2.74121 7.63333 3.14167C7.73885 3.94172 7.93454 4.72727 8.21667 5.48333C8.32879 5.7816 8.35305 6.10576 8.28659 6.4174C8.22013 6.72904 8.06572 7.01509 7.84167 7.24167L6.78333 8.3M19.2083 0.875L0.875 19.2083"
            }
        }
    }
}