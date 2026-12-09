import QtQuick
import "../theme/DesignTokens" as Tokens


Rectangle {
    id: cameraPreview

    enum Property_1 { Property_1_Default, Property_1_Disabled, Property_1_Error}

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property int currentProperty_1: CameraPreview.Property_1.Property_1_Default

    width: 352
    height: 198
    radius: 12
    clip: true

    color: currentTokens.colors.subtextColor
    Behavior on color { ColorAnimation { duration: 200 } }

    Text {
        id: element

        anchors.centerIn: parent
        height: 22
        width: 119

        color: currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        lineHeight: 22.40
        lineHeightMode: Text.FixedHeight
        text: qsTr("Предпросмотр")
        textFormat: Text.PlainText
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