import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: select_Field

    enum State_1 { State_1_Default, State_1_Error, State_1_Disabled }
    enum Value_Type { Value_Type_Default, Value_Type_Placeholder }

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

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
    property bool has_Error: false
    property bool has_Label: true
    property string label: "Label"
    property bool open: false
    property string value: "Value"

    signal clicked()

    width: 120
    height: 70
    color: "transparent"

    Text {
        id: label

        width: 121
        height: 22

        anchors.left: parent.left
        anchors.top: parent.top

        color: select_Field.currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignTop
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.label
        textFormat: Text.PlainText
        visible: select_Field.has_Label
        wrapMode: Text.Wrap
    }

    Text {
        id: description

        width: 241
        height: 22

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 30

        color: select_Field.currentTokens.colors.subtextColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignTop
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.description
        textFormat: Text.PlainText
        visible: select_Field.has_Description
        wrapMode: Text.Wrap
    }

    Rectangle {
        id: select

        width: 120
        height: 40
        radius: 8

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 30

        color: select_Field.currentTokens.colors.backgroundColor
        border.width: 1
        border.color: select_Field.currentTokens.colors.borderColor

        Behavior on color { ColorAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }

        Text {
            id: value

            width: 69
            height: 16

            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.top: parent.top
            anchors.topMargin: 12

            color: select_Field.currentValue_Type === Select_Field.Value_Type.Value_Type_Placeholder
                ? select_Field.currentTokens.colors.subtextColor
                : select_Field.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 16
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignTop
            lineHeight: 16
            lineHeightMode: Text.FixedHeight
            text: select_Field.value
            textFormat: Text.PlainText
            elide: Text.ElideRight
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
                    strokeColor: select_Field.currentTokens.colors.textColor
                    strokeWidth: 1.6
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    PathSvg {
                        path: "M 4 6 L 8 10 L 12 6"
                    }
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            enabled: select_Field._currentState !== Select_Field.State_1.State_1_Disabled
            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: {
                select_Field.open = !select_Field.open
                select_Field.clicked()
            }
        }

        Rectangle {
            id: options

            width: parent.width
            height: 36
            radius: 8

            anchors.left: parent.left
            anchors.top: parent.bottom
            anchors.topMargin: 4

            color: select_Field.currentTokens.colors.panelColor
            border.width: 1
            border.color: select_Field.currentTokens.colors.borderColor
            visible: select_Field.open && select_Field._currentState !== Select_Field.State_1.State_1_Disabled
            z: 20

            Text {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: Text.AlignVCenter
                text: qsTr("Список скоро появится")
                font.family: "Inter"
                font.pixelSize: 14
                color: select_Field.currentTokens.colors.subtextColor
                elide: Text.ElideRight
            }
        }
    }

    Text {
        id: error

        width: 121
        height: 22

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 78

        color: select_Field.currentTokens.colors.dangerColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignTop
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: select_Field.error
        textFormat: Text.PlainText
        visible: select_Field.has_Error && select_Field._currentState === Select_Field.State_1.State_1_Error
        wrapMode: Text.Wrap
    }

    states: [
        State {
            name: "State=Default"
            when: select_Field._currentState === Select_Field.State_1.State_1_Default

            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: select_Field.currentTokens.colors.textColor
                description.color: select_Field.currentTokens.colors.subtextColor
                error.visible: false
                label.color: select_Field.currentTokens.colors.textColor
                select.border.color: select_Field.currentTokens.colors.borderColor
                select.color: select_Field.currentTokens.colors.backgroundColor
                select_Field.height: 70
            }
        },
        State {
            name: "State=Error"
            when: select_Field._currentState === Select_Field.State_1.State_1_Error

            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: select_Field.currentTokens.colors.textColor
                description.color: select_Field.currentTokens.colors.subtextColor
                error.visible: select_Field.has_Error
                label.color: select_Field.currentTokens.colors.textColor
                select.border.color: select_Field.currentTokens.colors.dangerColor
                select.color: select_Field.currentTokens.colors.backgroundColor
                select_Field.height: 100
            }
        },
        State {
            name: "State=Disabled"
            when: select_Field._currentState === Select_Field.State_1.State_1_Disabled

            PropertyChanges {
                chevron_down.icon_ShapePath0StrokeColor: select_Field.currentTokens.colors.subtextColor
                description.color: select_Field.currentTokens.colors.subtextColor
                error.visible: false
                label.color: select_Field.currentTokens.colors.subtextColor
                options.visible: false
                select.border.color: select_Field.currentTokens.colors.borderColor
                select.color: select_Field.currentTokens.colors.panelColor
                select_Field.height: 70
            }
        }
    ]
}