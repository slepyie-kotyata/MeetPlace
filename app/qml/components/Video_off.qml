import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: video_off

    enum Size { Size_20, Size_24, Size_32, Size_40, Size_48, Size_16 }

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    property alias iconHeight: icon.height
    property alias iconWidth: icon.width
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth
    property alias icon_ShapePath0_PathSvg0Path: icon_ShapePath0_PathSvg0.path

    property int currentSize: Video_off.Size.Size_48

    width: 48
    height: 48
    clip: true
    color: "transparent"

    Shape {
        id: icon

        width: 44
        height: 44

        anchors.centerIn: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: "transparent"
            fillRule: ShapePath.WindingFill
            strokeColor: video_off.currentTokens.colors.textColor
            strokeWidth: 1.67
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
            }
        }
    }

    states: [
        State {
            name: "Size=48"
            when: video_off.currentSize === Video_off.Size.Size_48

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041667
                icon.anchors.leftMargin: icon.parent.width * 0.041667
                icon.anchors.rightMargin: icon.parent.width * 0.041667
                icon.anchors.topMargin: icon.parent.height * 0.041667
                icon.height: 44
                icon.width: 44
                icon_ShapePath0.strokeWidth: 4
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 48
                video_off.width: 48
            }
        },
        State {
            name: "Size=16"
            when: video_off.currentSize === Video_off.Size.Size_16

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041458
                icon.anchors.leftMargin: icon.parent.width * 0.041875
                icon.anchors.rightMargin: icon.parent.width * 0.041458
                icon.anchors.topMargin: icon.parent.height * 0.041875
                icon.height: 14.67
                icon.width: 14.67
                icon_ShapePath0.strokeWidth: 1.60
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 16
                video_off.width: 16
            }
        },
        State {
            name: "Size=20"
            when: video_off.currentSize === Video_off.Size.Size_20

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041833
                icon.anchors.leftMargin: icon.parent.width * 0.0415
                icon.anchors.rightMargin: icon.parent.width * 0.041833
                icon.anchors.topMargin: icon.parent.height * 0.0415
                icon.height: 18.33
                icon.width: 18.33
                icon_ShapePath0.strokeWidth: 2
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 20
                video_off.width: 20
            }
        },
        State {
            name: "Size=24"
            when: video_off.currentSize === Video_off.Size.Size_24

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041667
                icon.anchors.leftMargin: icon.parent.width * 0.041667
                icon.anchors.rightMargin: icon.parent.width * 0.041667
                icon.anchors.topMargin: icon.parent.height * 0.041667
                icon.height: 22
                icon.width: 22
                icon_ShapePath0.strokeWidth: 2.50
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 24
                video_off.width: 24
            }
        },
        State {
            name: "Size=32"
            when: video_off.currentSize === Video_off.Size.Size_32

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041771
                icon.anchors.leftMargin: icon.parent.width * 0.041563
                icon.anchors.rightMargin: icon.parent.width * 0.041771
                icon.anchors.topMargin: icon.parent.height * 0.041563
                icon.height: 29.33
                icon.width: 29.33
                icon_ShapePath0.strokeWidth: 3
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 32
                video_off.width: 32
            }
        },
        State {
            name: "Size=40"
            when: video_off.currentSize === Video_off.Size.Size_40

            PropertyChanges {
                icon.anchors.bottomMargin: icon.parent.height * 0.041583
                icon.anchors.leftMargin: icon.parent.width * 0.04175
                icon.anchors.rightMargin: icon.parent.width * 0.041583
                icon.anchors.topMargin: icon.parent.height * 0.04175
                icon.height: 36.67
                icon.width: 36.67
                icon_ShapePath0.strokeWidth: 3.50
                icon_ShapePath0_PathSvg0.path: "M13.3334 13.3333V14.1666C13.3334 14.6087 13.1578 15.0326 12.8452 15.3452C12.5327 15.6577 12.1087 15.8333 11.6667 15.8333H2.50004C2.05801 15.8333 1.63409 15.6577 1.32153 15.3452C1.00897 15.0326 0.833374 14.6087 0.833374 14.1666V5.83331C0.833374 5.39129 1.00897 4.96736 1.32153 4.6548C1.63409 4.34224 2.05801 4.16665 2.50004 4.16665H4.16671M8.88337 4.16665H11.6667C12.1087 4.16665 12.5327 4.34224 12.8452 4.6548C13.1578 4.96736 13.3334 5.39129 13.3334 5.83331V8.61665L14.1667 9.44998L19.1667 5.83331V14.1666M0.833374 0.833313L19.1667 19.1666"
                video_off.height: 40
                video_off.width: 40
            }
        }
    ]
}