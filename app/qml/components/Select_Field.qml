import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: select_Field

    enum State_1 { State_1_Default, State_1_Error, State_1_Disabled}
    enum Value_Type { Value_Type_Default, Value_Type_Placeholder}

    property alias chevron_downIcon_ShapePath0StrokeColor: chevron_down.icon_ShapePath0StrokeColor
    property alias labelColor: label.color
    property alias labelWidth: label.width
    property alias selectBorderColor: select.border.color
    property alias selectColor: select.color
    property alias selectWidth: select.width
    property alias valueColor: value.color
    property alias valueWidth: value.width

    property int _currentState: Select_Field.State_1.State_1_Default
    property int currentValue_Type: Select_Field.Value_Type.Value_Type_Default
    property string description: "Description"
    property string error: "Error"
    property bool has_Description: false
    property bool has_Error: true
    property bool has_Label: true
    property string label: "Label"
    property bool open: false
    property string value: "Value"

    height: 70
    width: 120

    color: "transparent"

    Text {
        id: label

        height: 22
        width: 121

        anchors.left: parent.left
        anchors.top: parent.top

        color: "#1e1e1e"
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.label
        verticalAlignment: Text.AlignTop
        visible: select_Field.has_Label
        wrapMode: Text.Wrap
    }
    Text {
        id: description

        height: 22
        width: 241

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 30

        color: "#757575"
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.description
        verticalAlignment: Text.AlignTop
        visible: select_Field.has_Description
        wrapMode: Text.Wrap
    }
    Rectangle {
        id: select

        height: 40
        width: 120

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 30

        border.color: "#d9d9d9"
        border.width: 1
        color: "#ffffff"
        radius: 8

        Text {
            id: value

            height: 16
            width: 69

            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.top: parent.top
            anchors.topMargin: 12

            color: "#1e1e1e"
            font.family: "Inter"
            font.pixelSize: 16
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            lineHeight: 16
            lineHeightMode: Text.FixedHeight
            text: select_Field.value
            verticalAlignment: Text.AlignTop
            wrapMode: Text.Wrap
        }
        Item {
                    id: chevron_down

                    width: 16
                    height: 16
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter

                    property alias icon_ShapePath0StrokeColor: chevronPath.strokeColor

                    Shape {
                        anchors.fill: parent
                        antialiasing: true
                        preferredRendererType: Shape.CurveRenderer

                        ShapePath {
                            id: chevronPath

                            fillColor: "transparent"
                            strokeColor: "#1a1a1e"
                            strokeWidth: 1.6
                            capStyle: ShapePath.RoundCap
                            joinStyle: ShapePath.RoundJoin

                            PathSvg {
                                path: "M 4 6 L 8 10 L 12 6"
                            }
                        }
                    }
                }
        Image {
            id: options

            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.top: parent.top
            anchors.topMargin: 5

            source: Qt.resolvedUrl("assets/options.png")
            visible: select_Field.open
        }
    }
    Text {
        id: error

        height: 22
        width: 121

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 78

        color: "#900b09"
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.error
        verticalAlignment: Text.AlignTop
        visible: select_Field.has_Error
        wrapMode: Text.Wrap
    }

    states: [
        State {
            name: "State=Default, Value Type=Default"
            when: select_Field._currentState === Select_Field.State_1.State_1_Default && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Default
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#1e1e1e"
                description.color: "#757575"
                error.visible: false
                label.color: "#1e1e1e"
                options.source: Qt.resolvedUrl("assets/options.png")
                select.border.color: "#d9d9d9"
                select.color: "#ffffff"
                select_Field.height: 70
                value.color: "#1e1e1e"
            }
        },
        State {
            name: "State=Default, Value Type=Placeholder"
            when: select_Field._currentState === Select_Field.State_1.State_1_Default && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Placeholder
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#1e1e1e"
                description.color: "#757575"
                error.visible: false
                label.color: "#1e1e1e"
                options.source: Qt.resolvedUrl("assets/options_3.png")
                select.border.color: "#d9d9d9"
                select.color: "#ffffff"
                select_Field.height: 70
                value.color: "#b3b3b3"
            }
        },
        State {
            name: "State=Error, Value Type=Default"
            when: select_Field._currentState === Select_Field.State_1.State_1_Error && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Default
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#1e1e1e"
                description.color: "#757575"
                label.color: "#1e1e1e"
                options.source: Qt.resolvedUrl("assets/options_2.png")
                select.border.color: "#900b09"
                select.color: "#ffffff"
                select_Field.height: 100
                value.color: "#1e1e1e"
            }
        },
        State {
            name: "State=Error, Value Type=Placeholder"
            when: select_Field._currentState === Select_Field.State_1.State_1_Error && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Placeholder
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#1e1e1e"
                description.color: "#757575"
                label.color: "#1e1e1e"
                options.source: Qt.resolvedUrl("assets/options_1.png")
                select.border.color: "#900b09"
                select.color: "#ffffff"
                select_Field.height: 100
                value.color: "#b3b3b3"
            }
        },
        State {
            name: "State=Disabled, Value Type=Default"
            when: select_Field._currentState === Select_Field.State_1.State_1_Disabled && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Default
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#b3b3b3"
                description.color: "#b3b3b3"
                error.visible: false
                label.color: "#b3b3b3"
                options.visible: false
                select.border.color: "#b3b3b3"
                select.color: "#d9d9d9"
                select_Field.height: 70
                value.color: "#b3b3b3"
            }
        },
        State {
            name: "State=Disabled, Value Type=Placeholder"
            when: select_Field._currentState === Select_Field.State_1.State_1_Disabled && select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Placeholder
    
            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: "#b3b3b3"
                description.color: "#b3b3b3"
                error.visible: false
                label.color: "#b3b3b3"
                options.visible: false
                select.border.color: "#b3b3b3"
                select.color: "#d9d9d9"
                select_Field.height: 70
                value.color: "#b3b3b3"
            }
        }
    ]
}