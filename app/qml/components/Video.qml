import QtQuick
import QtQuick.Shapes

Rectangle {
    id: video

    enum Size { Size_20, Size_24, Size_32, Size_40, Size_48, Size_16}

    property alias iconHeight: icon.height
    property alias iconWidth: icon.width
    property alias icon_ShapePath0StrokeColor: icon_ShapePath0.strokeColor
    property alias icon_ShapePath0StrokeWidth: icon_ShapePath0.strokeWidth
    property alias icon_ShapePath0_PathSvg0Path: icon_ShapePath0_PathSvg0.path
    property alias icon_ShapePath1StrokeColor: icon_ShapePath1.strokeColor
    property alias icon_ShapePath1StrokeWidth: icon_ShapePath1.strokeWidth
    property alias icon_ShapePath1_PathSvg0Path: icon_ShapePath1_PathSvg0.path

    property int currentSize: Video.Size.Size_48

    height: 48
    width: 48

    clip: true
    color: "transparent"

    Shape {
        id: icon

        height: 28
        width: 44

        anchors.centerIn: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: icon_ShapePath0

            fillColor: currentTokens.colors.panelColor
            fillRule: ShapePath.WindingFill
            strokeColor: currentTokens.colors.textColor
            strokeWidth: 1.67

            PathSvg {
                id: icon_ShapePath0_PathSvg0

                path: "M 44 4 L 30 14 L 44 24 L 44 4 Z"
            }
        }
        ShapePath {
            id: icon_ShapePath1

            fillColor: currentTokens.colors.panelColor
            fillRule: ShapePath.WindingFill
            strokeColor: currentTokens.colors.textColor
            strokeWidth: 1.67

            PathSvg {
                id: icon_ShapePath1_PathSvg0

                path: "M 26 0 L 4 0 C 1.790860891342163 0 0 1.790860891342163 0 4 L 0 24 C 0 26.209138870239258 1.790860891342163 28 4 28 L 26 28 C 28.209138870239258 28 30 26.209138870239258 30 24 L 30 4 C 30 1.790860891342163 28.209138870239258 0 26 0 Z"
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
                icon_ShapePath0_PathSvg0.path: "M 44 4 L 30 14 L 44 24 L 44 4 Z"
                icon_ShapePath1.strokeWidth: 4
                icon_ShapePath1_PathSvg0.path: "M 26 0 L 4 0 C 1.790860891342163 0 0 1.790860891342163 0 4 L 0 24 C 0 26.209138870239258 1.790860891342163 28 4 28 L 26 28 C 28.209138870239258 28 30 26.209138870239258 30 24 L 30 4 C 30 1.790860891342163 28.209138870239258 0 26 0 Z"
                video.height: 48
                video.width: 48
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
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
                icon_ShapePath0_PathSvg0.path: "M 14.666666030883789 1.3333332334245942 L 9.99999949715354 4.666666507720947 L 14.666666030883789 8.000000163487034 L 14.666666030883789 1.3333332334245942 Z"
                icon_ShapePath1.strokeWidth: 1.60
                icon_ShapePath1_PathSvg0.path: "M 8.666666637767454 0 L 1.3333333362232571 0 C 0.5969536459737346 0 0 0.5969536426466601 0 1.333333328792028 L 0 8.000000163487034 C 0 8.73637942047895 0.5969536459737346 9.333333015441895 1.3333333362232571 9.333333015441895 L 8.666666637767454 9.333333015441895 C 9.403046661802996 9.333333015441895 10.000000260093014 8.73637942047895 10.000000260093014 8.000000163487034 L 10.000000260093014 1.333333328792028 C 10.000000260093014 0.5969536426466601 9.403046661802996 0 8.666666637767454 0 Z"
                video.height: 16
                video.width: 16
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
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
                icon_ShapePath0_PathSvg0.path: "M 18.333332061767578 1.6666665077209473 L 12.499999046325684 5.8333330154418945 L 18.333332061767578 10 L 18.333332061767578 1.6666665077209473 Z"
                icon_ShapePath1.strokeWidth: 2
                icon_ShapePath1_PathSvg0.path: "M 10.833333015441895 0 L 1.6666666269302368 0 C 0.7461920380592346 0 0 0.7461920380592346 0 1.6666666269302368 L 0 10 C 0 10.9204740524292 0.7461920380592346 11.666666030883789 1.6666666269302368 11.666666030883789 L 10.833333015441895 11.666666030883789 C 11.75380802154541 11.666666030883789 12.5 10.9204740524292 12.5 10 L 12.5 1.6666666269302368 C 12.5 0.7461920380592346 11.75380802154541 0 10.833333015441895 0 Z"
                video.height: 20
                video.width: 20
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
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
                icon_ShapePath0_PathSvg0.path: "M 22 2 L 15 7 L 22 12 L 22 2 Z"
                icon_ShapePath1.strokeWidth: 2.50
                icon_ShapePath1_PathSvg0.path: "M 13 0 L 2 0 C 0.8954304456710815 0 0 0.8954304456710815 0 2 L 0 12 C 0 13.104569435119629 0.8954304456710815 14 2 14 L 13 14 C 14.104569435119629 14 15 13.104569435119629 15 12 L 15 2 C 15 0.8954304456710815 14.104569435119629 0 13 0 Z"
                video.height: 24
                video.width: 24
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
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
                icon_ShapePath0_PathSvg0.path: "M 29.33333396911621 2.6666665077209473 L 20.000001907348633 9.333333015441895 L 29.33333396911621 16 L 29.33333396911621 2.6666665077209473 Z"
                icon_ShapePath1.strokeWidth: 3
                icon_ShapePath1_PathSvg0.path: "M 17.33333396911621 0 L 2.6666667461395264 0 C 1.1939072608947754 0 0 1.1939072608947754 0 2.6666667461395264 L 0 16 C 0 17.472759246826172 1.1939072608947754 18.666667938232422 2.6666667461395264 18.666667938232422 L 17.33333396911621 18.666667938232422 C 18.806093215942383 18.666667938232422 20 17.472759246826172 20 16 L 20 2.6666667461395264 C 20 1.1939072608947754 18.806093215942383 0 17.33333396911621 0 Z"
                video.height: 32
                video.width: 32
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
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
                icon_ShapePath0_PathSvg0.path: "M 36.666664123535156 3.3333330154418945 L 24.999998092651367 11.666666030883789 L 36.666664123535156 20 L 36.666664123535156 3.3333330154418945 Z"
                icon_ShapePath1.strokeWidth: 3.50
                icon_ShapePath1_PathSvg0.path: "M 21.66666603088379 0 L 3.3333332538604736 0 C 1.4923840761184692 0 0 1.4923840761184692 0 3.3333332538604736 L 0 20 C 0 21.8409481048584 1.4923840761184692 23.333332061767578 3.3333332538604736 23.333332061767578 L 21.66666603088379 23.333332061767578 C 23.50761604309082 23.333332061767578 25 21.8409481048584 25 20 L 25 3.3333332538604736 C 25 1.4923840761184692 23.50761604309082 0 21.66666603088379 0 Z"
                video.height: 40
                video.width: 40
            }
            AnchorChanges {
                anchors.left: icon.parent.left
                anchors.top: icon.parent.top
    
                target: icon
            }
        }
    ]
}