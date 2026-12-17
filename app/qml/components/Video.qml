
import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: video

    enum Size { Size_20, Size_24, Size_32, Size_40, Size_48, Size_16 }

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property int currentSize: Video.Size.Size_48

    readonly property real sizePixels: {
        switch (currentSize) {
        case Video.Size.Size_16: return 16
        case Video.Size.Size_20: return 20
        case Video.Size.Size_24: return 24
        case Video.Size.Size_32: return 32
        case Video.Size.Size_40: return 40
        case Video.Size.Size_48: return 48
        default: return 20
        }
    }

    readonly property real iconStrokeWidth: sizePixels * 0.083333

    property alias iconHeight: icon.height
    property alias iconWidth: icon.width
    property alias icon_ShapePath0StrokeColor: icon_ShapePath0.strokeColor
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth
    property alias icon_ShapePath0_PathSvg0Path: icon_ShapePath0_PathSvg0.path
    property alias icon_ShapePath1StrokeColor: icon_ShapePath1.strokeColor
    property alias icon_ShapePath1StrokeWidth: icon_ShapePath1.strokeWidth
    property alias icon_ShapePath1_PathSvg0Path: icon_ShapePath1_PathSvg0.path

    width: sizePixels
    height: sizePixels

    clip: true
    color: "transparent"

    Shape {
        id: icon

        width: 20
        height: 13.333

        anchors.centerIn: parent

        scale: Math.min(
            video.width / (width + iconStrokeWidth),
            video.height / (height + iconStrokeWidth)
        )

        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: "transparent"
            fillRule: ShapePath.WindingFill

            strokeColor: video.currentTokens.colors.textColor
            strokeWidth: video.iconStrokeWidth

            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
            }
        }

        ShapePath {
            id: icon_ShapePath1

            fillColor: "transparent"
            fillRule: ShapePath.WindingFill

            strokeColor: video.currentTokens.colors.textColor
            strokeWidth: video.iconStrokeWidth

            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath1_PathSvg0

                path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
            }
        }
    }
}
