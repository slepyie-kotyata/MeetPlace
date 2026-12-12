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
                const room = Call.newRoomId()
                console.info("Meeting ID: " + room)
                Call.joinRoom(room)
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
            onClicked: joinDialog.open()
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
    // Temporary room-code prompt until the meeting flow is available in the UI.
    Controls.Dialog {
        id: joinDialog

        anchors.centerIn: parent
        width: 320
        modal: true
        title: qsTr("Присоединиться к встрече")
        palette.window: currentTokens.colors.panelColor
        palette.windowText: currentTokens.colors.textColor
        palette.button: currentTokens.colors.panelColor
        palette.buttonText: currentTokens.colors.textColor
        standardButtons: Controls.Dialog.Ok | Controls.Dialog.Cancel

        onAboutToShow: roomField.clear()
        onOpened: roomField.forceActiveFocus()
        onAccepted: {
            const room = roomField.text.trim()
            if (!room)
                return
            homeAppWindow.isMeetingOpen = true
            Call.joinRoom(room)
        }

        Component.onCompleted: standardButton(Controls.Dialog.Ok).enabled = Qt.binding(() => roomField.text.trim().length > 0)

        contentItem: ControlsTextField {
            id: roomField
            isDarkMode: homeAppWindow.isDarkMode
            controlsTextFieldPlaceholder: qsTr("ID комнаты")
            onAccepted: {
                if (text.trim())
                    joinDialog.accept()
            }
        }
    }

    Rectangle {
        id: frame_1

        height: parent.height
        width: 94

        anchors.right: parent.right
        anchors.top: parent.top

        clip: true
        color: currentTokens.colors.panelColor

        visible: !homeAppWindow.isMeetingOpen

        ControlsButton {
            id: controlsButton
            x: 27
            y: 24

            width: 40
            height: 40

            isDarkMode: homeAppWindow.isDarkMode
            buttonColor: homeAppWindow.currentTokens.colors.primaryColor
            iconType: "settings"
            onClicked: homeAppWindow.openSettingsRequested("sound")
        }

        ControlsButton {
            id: controlsButton_1
            x: 27
            y: 84

            width: 40
            height: 40

            isDarkMode: homeAppWindow.isDarkMode
            buttonColor: homeAppWindow.currentTokens.colors.primaryColor
            iconType: "profile"
            onClicked: homeAppWindow.openSettingsRequested("profile")
        }
    }

}
