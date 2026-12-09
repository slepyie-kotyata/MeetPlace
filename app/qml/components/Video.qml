import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: video

    enum Size { Size_20, Size_24, Size_32, Size_40, Size_48, Size_16 }

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property alias iconHeight: icon.height
    property alias iconWidth: icon.width
    property alias icon_ShapePath0StrokeColor: icon_ShapePath0.strokeColor
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth
    property alias icon_ShapePath0_PathSvg0Path: icon_ShapePath0_PathSvg0.path
    property alias icon_ShapePath1StrokeColor: icon_ShapePath1.strokeColor
    property alias icon_ShapePath1StrokeWidth: icon_ShapePath1.strokeWidth
    property alias icon_ShapePath1_PathSvg0Path: icon_ShapePath1_PathSvg0.path

    property int currentSize: Video.Size.Size_48

    width: 48
    height: 48
    clip: true
    color: "transparent"

    Shape {
        id: icon

        width: 44
        height: 28

        anchors.centerIn: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: "transparent"
            fillRule: ShapePath.WindingFill
            strokeColor: video.currentTokens.colors.textColor
            strokeWidth: 1.67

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
            strokeWidth: 1.67

            PathSvg {
                id: icon_ShapePath1_PathSvg0

                path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
            }
        }
    }

    states: [
        State {
            name: "Size=48"
            when: video.currentSize === Video.Size.Size_48

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208333
                icon.anchors.leftMargin: icon.parent.width * 0.041667
                icon.anchors.rightMargin: icon.parent.width * 0.041667
                icon.anchors.topMargin: icon.parent.height * 0.208333
                icon.height: 28
                icon.width: 44
                icon_ShapePath0.strokeWidth: 4
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 4
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 48
                video.width: 48
            }
        },
        State {
            name: "Size=16"
            when: video.currentSize === Video.Size.Size_16

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208542
                icon.anchors.leftMargin: icon.parent.width * 0.041875
                icon.anchors.rightMargin: icon.parent.width * 0.041458
                icon.anchors.topMargin: icon.parent.height * 0.208125
                icon.height: 9.33
                icon.width: 14.67
                icon_ShapePath0.strokeWidth: 1.60
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 1.60
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 16
                video.width: 16
            }
        },
        State {
            name: "Size=20"
            when: video.currentSize === Video.Size.Size_20

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208167
                icon.anchors.leftMargin: icon.parent.width * 0.0415
                icon.anchors.rightMargin: icon.parent.width * 0.041833
                icon.anchors.topMargin: icon.parent.height * 0.2085
                icon.height: 11.67
                icon.width: 18.33
                icon_ShapePath0.strokeWidth: 2
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 2
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 20
                video.width: 20
            }
        },
        State {
            name: "Size=24"
            when: video.currentSize === Video.Size.Size_24

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208333
                icon.anchors.leftMargin: icon.parent.width * 0.041667
                icon.anchors.rightMargin: icon.parent.width * 0.041667
                icon.anchors.topMargin: icon.parent.height * 0.208333
                icon.height: 14
                icon.width: 22
                icon_ShapePath0.strokeWidth: 2.50
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 2.50
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 24
                video.width: 24
            }
        },
        State {
            name: "Size=32"
            when: video.currentSize === Video.Size.Size_32

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208229
                icon.anchors.leftMargin: icon.parent.width * 0.041563
                icon.anchors.rightMargin: icon.parent.width * 0.041771
                icon.anchors.topMargin: icon.parent.height * 0.208437
                icon.height: 18.67
                icon.width: 29.33
                icon_ShapePath0.strokeWidth: 3
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 3
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 32
                video.width: 32
            }
        },
        State {
            name: "Size=40"
            when: video.currentSize === Video.Size.Size_40

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.208417
                icon.anchors.leftMargin: icon.parent.width * 0.04175
                icon.anchors.rightMargin: icon.parent.width * 0.041583
                icon.anchors.topMargin: icon.parent.height * 0.20825
                icon.height: 23.33
                icon.width: 36.67
                icon_ShapePath0.strokeWidth: 3.50
                icon_ShapePath0_PathSvg0.path: "M19.1667 2.49998L13.3334 6.66665L19.1667 10.8333V2.49998Z"
                icon_ShapePath1.strokeWidth: 3.50
                icon_ShapePath1_PathSvg0.path: "M2.50004 0.833313H11.6667C12.5872 0.833313 13.3334 1.57951 13.3334 2.49998V10.8333C13.3334 11.7538 12.5872 12.5 11.6667 12.5H2.50004C1.57957 12.5 0.833374 11.7538 0.833374 10.8333V2.49998C0.833374 1.57951 1.57957 0.833313 2.50004 0.833313Z"
                video.height: 40
                video.width: 40
            }
        }
    ]
}