import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: mic

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property color iconColor: currentTokens.colors.textColor

    width: 20
    height: 20
    color: "transparent"
    clip: true

    Shape {
        id: icon

        width: 14
        height: 20

        anchors.centerIn: parent

        scale: Math.min(
            parent.width / 14,
            parent.height / 20
        )

        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: mic.iconColor
            strokeWidth: 1.67
            fillColor: "transparent"

            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: "M0.834961 8.33331V9.99998C0.834961 11.5471 1.44954 13.0308 2.5435 14.1248C3.63747 15.2187 5.1212 15.8333 6.66829 15.8333C8.21539 15.8333 9.69912 15.2187 10.7931 14.1248C11.887 13.0308 12.5016 11.5471 12.5016 9.99998V8.33331M6.66829 15.8333V19.1666M3.33496 19.1666H10.0016M6.66829 0.833313C6.00525 0.833313 5.36937 1.09671 4.90053 1.56555C4.43169 2.03439 4.16829 2.67027 4.16829 3.33331V9.99998C4.16829 10.663 4.43169 11.2989 4.90053 11.7677C5.36937 12.2366 6.00525 12.5 6.66829 12.5C7.33134 12.5 7.96722 12.2366 8.43606 11.7677C8.9049 11.2989 9.16829 10.663 9.16829 9.99998V3.33331C9.16829 2.67027 8.9049 2.03439 8.43606 1.56555C7.96722 1.09671 7.33134 0.833313 6.66829 0.833313Z"
            }
        }
    }
}
