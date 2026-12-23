import QtQuick
import QtQuick.Controls.Basic as Controls
import MeetPlace.Core 1.0
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: homeAppWindow

    property bool isDarkMode: false
    property bool isMeetingOpen: false

    anchors.fill: parent

    clip: true
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    signal createMeetingRequested()
    signal openSettingsRequested(string initialTab)

    color: currentTokens.colors.backgroundColor

    Loader {
        id: screenLoader

        anchors.fill: parent

        active: homeAppWindow.isMeetingOpen
        source: active ? "VideoCallScreen.qml" : ""

        onLoaded: {
            if (item)
                item.isDarkMode = homeAppWindow.isDarkMode
        }

        z: 10
    }
    Connections {
        target: homeAppWindow

        function onIsDarkModeChanged() {
            if (screenLoader.item)
                screenLoader.item.isDarkMode = homeAppWindow.isDarkMode
        }
    }
    Connections {
            target: screenLoader.item

            function onLeaveMeetingRequested() {
                Call.leaveCall()
                homeAppWindow.isMeetingOpen = false
            }

            function onOpenSettingsRequested(initialTab) {
                homeAppWindow.openSettingsRequested(initialTab)
            }
        }
    Rectangle {
        id: authCard

        height: 223
        width: 400
        anchors.centerIn: parent
        color: currentTokens.colors.panelColor
        radius: 12

        visible: !homeAppWindow.isMeetingOpen

        Text {
            id: titleText

            height: 29
            width: 197

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 0.50
            anchors.top: parent.top
            anchors.topMargin: 35

            color: currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Начать общение")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
        MainButton_Light {
            id: mainButton_Light
            isDarkMode: homeAppWindow.isDarkMode

            x: 40
            y: 144

            height: 41
            width: 320
            labelText: "Создать встречу"
            font.weight: Font.Normal
            labelX: 16
            labelY: 12.50
            mainButton_LightHeight: 41
            mainButton_LightWidth: 320

            mainButton_LightColor: currentTokens.colors.primaryColor
            labelColor: currentTokens.colors.textColor
            status_1: MainButton_Light.Status.Status_Default

            onClicked: {
                homeAppWindow.isMeetingOpen = true
                Call.createRoom()
            }
        }
        MainButton_Light {
            id: mainButton_Light_1
            isDarkMode: homeAppWindow.isDarkMode

            x: 40
            y: 84

            height: 41
            width: 320
            labelText: "Присоединиться"
            font.weight: Font.Normal
            labelX: 16
            labelY: 12.50
            mainButton_LightHeight: 41
            mainButton_LightWidth: 320

            mainButton_LightColor: currentTokens.colors.primaryColor
            labelColor: currentTokens.colors.textColor
            onClicked: {
                joinDialog.visible = true
            }
        }
        Rectangle {
            id: frame_2

            height: 1
            width: 1

            anchors.left: parent.left
            anchors.leftMargin: 98
            anchors.top: parent.top
            anchors.topMargin: 166

            clip: true
            color: "transparent"
        }
    }
    Join_window {
            id: joinDialog

            anchors.centerIn: parent
            isDarkMode: homeAppWindow.isDarkMode

            onJoinRequested: function(room) {
                const trimmed = (room || "").trim()
                if (trimmed.length === 0)
                    return

                homeAppWindow.isMeetingOpen = true
                Call.joinRoom(trimmed)
                joinDialog.visible = false
            }

            onCloseRequested: {
                joinDialog.visible = false
            }
        }

    Rectangle {
        id: frame_1

        height: parent.height
        width: Math.min(94, Math.max(64, parent.width * 0.12))

        anchors.right: parent.right
        anchors.top: parent.top

        clip: true
        color: currentTokens.colors.primaryColor

        visible: !homeAppWindow.isMeetingOpen

        Rectangle {
            anchors.fill: parent
            color: currentTokens.colors.panelColor
            opacity: 0.50
            z: 1
        }

        ControlsButton {
            id: controlsButton
            y: 24
            z: 2

            width: 40
            height: 40

            anchors.horizontalCenter: parent.horizontalCenter

            isDarkMode: homeAppWindow.isDarkMode
            buttonColor: homeAppWindow.currentTokens.colors.primaryColor
            iconType: "settings"
            onClicked: homeAppWindow.openSettingsRequested("sound")
        }

        ControlsButton {
            id: controlsButton_1
            y: 84
            z: 2

            width: 40
            height: 40

            anchors.horizontalCenter: parent.horizontalCenter

            isDarkMode: homeAppWindow.isDarkMode
            buttonColor: homeAppWindow.currentTokens.colors.primaryColor
            iconType: "profile"
            onClicked: homeAppWindow.openSettingsRequested("profile")
        }
    }

}
