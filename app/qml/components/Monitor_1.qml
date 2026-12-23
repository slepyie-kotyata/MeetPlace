import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: monitor

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property alias iconHeight: icon.height
    property alias iconWidth: icon.width
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth
    property alias icon_ShapePath0_PathSvg0Path: icon_ShapePath0_PathSvg0.path

    width: 20
    height: 20
    clip: true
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
                strokeColor: monitor.currentTokens.colors.textColor
                strokeWidth: 1.67
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M5.83496 15.835H12.5016M9.16829 12.5017V15.835M2.50163 0.835022H15.835C16.7554 0.835022 17.5016 1.58121 17.5016 2.50169V10.835C17.5016 11.7555 16.7554 12.5017 15.835 12.5017H2.50163C1.58115 12.5017 0.834961 11.7555 0.834961 10.835V2.50169C0.834961 1.58121 1.58115 0.835022 2.50163 0.835022Z"
            }
        }
    }
}