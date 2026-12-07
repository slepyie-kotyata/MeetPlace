import QtQuick
import "../theme/DesignTokens" as Tokens


Rectangle {
    id: cameraPreview

    enum Property_1 { Property_1_Default, Property_1_Disabled, Property_1_Error}

    property int currentProperty_1: CameraPreview.Property_1.Property_1_Default

    height: 198
    width: 352

    clip: true
    color: Tokens.Light_mode.colors.subtextColor
    radius: 12

    Text {
        id: element

        height: 22
        width: 119

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: 0.50
        anchors.verticalCenter: parent.verticalCenter

        color: "#ffffff"
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: qsTr("Предпросмотр")
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignTop
    }

    states: [
        State {
            name: "Property 1=Default"
            when: cameraPreview.currentProperty_1 === CameraPreview.Property_1.Property_1_Default
        },
        State {
            name: "Property 1=Disabled"
            when: cameraPreview.currentProperty_1 === CameraPreview.Property_1.Property_1_Disabled
        },
        State {
            name: "Property 1=Error"
            when: cameraPreview.currentProperty_1 === CameraPreview.Property_1.Property_1_Error
        }
    ]
}