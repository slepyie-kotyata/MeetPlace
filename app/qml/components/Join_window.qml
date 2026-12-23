import QtQuick
import QtQuick.Controls as Controls
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: joinWindow

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode
                                      ? Tokens.Dark_mode
                                      : Tokens.Light_mode

    property string roomId: ""

    signal joinRequested(string room)
    signal closeRequested()

    visible: false

    width: 406
    height: 160

    radius: 12
    clip: true

    color: joinWindow.currentTokens.colors.primaryColor
    Rectangle {
        anchors.fill: parent
        color: currentTokens.colors.panelColor
        opacity: 0.50
        z: 1
    }

    Item {
        id: contentItem

        width: parent.width
        height: 69
        z: 2


        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 8


        Text {
            id: titleText

            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.top: parent.top

            width: 367
            height: 24
            z: 2

            color: joinWindow.currentTokens.colors.textColor

            font.family: "Inter"
            font.pixelSize: 20
            font.weight: Font.Normal

            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter

            text: qsTr("Присоединиться к встрече")
            textFormat: Text.PlainText
            wrapMode: Text.NoWrap
        }

        Rectangle {
            id: idTextField

            width: 197
            height: 30
            z: 2

            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.top: parent.top
            anchors.topMargin: 42

            radius: 8

            color: joinWindow.currentTokens.colors.backgroundColor

            border.color: roomMouseArea.containsMouse || roomInput.activeFocus
                          ? (joinWindow.isDarkMode
                             ? joinWindow.currentTokens.colors.accentColor
                             : joinWindow.currentTokens.colors.textColor)
                          : joinWindow.currentTokens.colors.borderColor

            border.width: 1

            Behavior on border.color {
                ColorAnimation {
                    duration: 150
                }
            }

            TextInput {
                id: roomInput

                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8

                verticalAlignment: TextInput.AlignVCenter

                color: joinWindow.currentTokens.colors.textColor

                font.family: "Inter"
                font.pixelSize: 12

                text: joinWindow.roomId
                onTextChanged: joinWindow.roomId = text

                clip: true
                selectByMouse: true

                Text {
                    anchors.fill: parent

                    verticalAlignment: Text.AlignVCenter

                    color: joinWindow.currentTokens.colors.subtextColor

                    font.family: "Inter"
                    font.pixelSize: 12

                    text: qsTr("ID комнаты")

                    visible: roomInput.text.length === 0
                             && !roomInput.activeFocus
                }

                Keys.onReturnPressed: {
                    const room = roomInput.text.trim()

                    if (room.length > 0)
                        joinWindow.joinRequested(room)
                }

                Keys.onEnterPressed: {
                    if (roomInput.text.trim().length > 0)
                        joinWindow.joinRequested(roomInput.text.trim())
                }
            }

            MouseArea {
                id: roomMouseArea

                anchors.fill: parent

                hoverEnabled: true
                acceptedButtons: Qt.NoButton
            }
        }
    }

    Item {
        id: buttons

        width: parent.width
        height: 40

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: 104
        z: 2

        Rectangle {
            id: joinButton

            width: 146
            height: 40

            anchors.left: parent.left
            anchors.leftMargin: 20

            radius: 4

            color: joinMouseArea.pressed
                   ? joinWindow.currentTokens.colors.borderColor
                   : joinWindow.currentTokens.colors.primaryColor

            border.width: joinMouseArea.containsMouse ? 1 : 0
            border.color: joinWindow.currentTokens.colors.accentColor

            opacity: roomInput.text.trim().length === 0 ? 0.55 : 1.0

            Behavior on border.width {
                NumberAnimation {
                    duration: 120
                }
            }

            Behavior on color {
                ColorAnimation {
                    duration: 120
                }
            }

            Text {
                anchors.centerIn: parent

                color: joinWindow.currentTokens.colors.textColor

                font.family: "Inter"
                font.pixelSize: 14

                text: qsTr("Присоединиться")
            }

            MouseArea {
                id: joinMouseArea

                anchors.fill: parent

                hoverEnabled: true

                cursorShape: roomInput.text.trim().length > 0
                             ? Qt.PointingHandCursor
                             : Qt.ArrowCursor

                enabled: roomInput.text.trim().length > 0

                onClicked: {
                    const room = roomInput.text.trim()

                    if (room.length === 0)
                        return

                    joinWindow.joinRequested(room)
                }
            }
        }

        Rectangle {
            id: cancelButton

            width: 102
            height: 40

            anchors.left: parent.left
            anchors.leftMargin: 284

            radius: 4

            color: cancelMouseArea.pressed
                   ? joinWindow.currentTokens.colors.backgroundColor
                   : joinWindow.currentTokens.colors.borderColor

            border.width: cancelMouseArea.containsMouse ? 1 : 0
            border.color: joinWindow.currentTokens.colors.accentColor

            Behavior on color {
                ColorAnimation {
                    duration: 120
                }
            }

            Behavior on border.width {
                NumberAnimation {
                    duration: 120
                }
            }

            Text {
                anchors.centerIn: parent

                color: joinWindow.currentTokens.colors.textColor

                font.family: "Inter"
                font.pixelSize: 14

                text: qsTr("Отмена")
            }

            MouseArea {
                id: cancelMouseArea

                anchors.fill: parent

                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: joinWindow.closeRequested()
            }
        }
    }
}