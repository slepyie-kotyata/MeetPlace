import QtQuick
import QtMultimedia
import MeetPlace.Core
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsCamera

    property bool isDarkMode: false
    property string mediaError: ""
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    readonly property int contentLeft: leftNav.width + 22

    signal tabSelected(string tab)
    signal backRequested()

    Component.onCompleted: {
        LocalCameraManager.videoSink = previewOutput.videoSink
        LocalCameraManager.start(LocalCameraManager.selectedCameraId)
    }
    Component.onDestruction: {
        LocalCameraManager.stop()
        if (LocalCameraManager.videoSink === previewOutput.videoSink)
            LocalCameraManager.videoSink = null
    }
    Connections {
        target: LocalCameraManager
        function onMediaErrorOccurred(code, message) { settingsCamera.mediaError = message }
    }

    border.color: settingsCamera.currentTokens.colors.borderColor
    border.width: 1
    clip: true
    color: settingsCamera.currentTokens.colors.panelColor
    radius: 12

    LeftNav {
           id: leftNav

           width: Math.min(255, Math.max(180, settingsCamera.width * 0.32))

           anchors.left: parent.left
           anchors.top: parent.top
           anchors.bottom: parent.bottom

           isDarkMode: settingsCamera.isDarkMode
           currentTab: "camera"

           onTabSelected: function(tab) {
               settingsCamera.tabSelected(tab)
           }

           onBackRequested: settingsCamera.backRequested()
       }

    ThemeSwitch {
        id: themeSwitch

        width: 48
        height: 24

        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20

        checked: settingsCamera.isDarkMode
        onToggled: {
            settingsCamera.isDarkMode = checked
        }
    }

    CameraPreview {
        id: cameraPreview

        anchors.left: previewHeader.left
        anchors.top: previewHeader.bottom
        anchors.topMargin: 12

        clip: true
        isDarkMode: settingsCamera.isDarkMode
        errorMessage: settingsCamera.mediaError

        VideoOutput {
            id: previewOutput
            anchors.fill: parent
            visible: LocalCameraManager.active && !cameraPreview.errorMessage
        }
    }

    Select_Field {
        id: cameraDeviceSelector

        z: 10
        isDarkMode: settingsCamera.isDarkMode

        width: 265

        anchors.left: leftNav.right
        anchors.leftMargin: 22
        anchors.top: setHeader.bottom
        anchors.topMargin: 16

        _currentState: Select_Field.State_1.State_1_Default
        chevron_downIcon_ShapePath0StrokeColor: settingsCamera.currentTokens.colors.textColor
        currentValue_Type: Select_Field.Value_Type.Value_Type_Default
        description: "Description"
        error: "Error"
        has_Description: false
        has_Error: false
        has_Label: true
        label: qsTr("Устройство камеры")
        labelColor: settingsCamera.currentTokens.colors.textColor
        labelWidth: 266
        open: false
        selectBorderColor: settingsCamera.currentTokens.colors.subtextColor
        selectColor: settingsCamera.currentTokens.colors.backgroundColor
        selectWidth: 265
        items: LocalCameraManager.cameras
        itemsEnabled: true
        value: {
            const device = items.find(d => d.id === LocalCameraManager.selectedCameraId)
            return device ? device.name : qsTr("Камеры не найдены")
        }
        onSelected: function(index) {
            settingsCamera.mediaError = ""
            LocalCameraManager.start(items[index].id)
        }
        valueColor: settingsCamera.currentTokens.colors.textColor
        valueWidth: 214
    }

    Text {
            id: previewHeader

            height: 22
            width: 266

            anchors.left: cameraDeviceSelector.left
            anchors.top: cameraDeviceSelector.bottom
            anchors.topMargin: 24

            color: settingsCamera.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 16
            font.weight: Font.Normal

            horizontalAlignment: Text.AlignLeft
            text: qsTr("Предпросмотр")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
            wrapMode: Text.Wrap
        }

    Rectangle {
        id: setHeader

        height: 29
        width: 90

        anchors.left: leftNav.right
        anchors.leftMargin: 22
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            anchors.fill: parent

            color: settingsCamera.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Камера")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
}
