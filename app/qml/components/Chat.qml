import QtQuick
import QtQuick.Shapes
import "../components"
import "../theme/DesignTokens" as Tokens
Rectangle {
    id: chat

    property bool isDarkMode: false
    required property var chatController
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal closeRequested()

    width: 352
    height: 952
    topLeftRadius: 12
    bottomLeftRadius: 12
    clip: true

    color: chat.currentTokens.colors.panelColor

    Item {
            id: headerBar

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 11
            anchors.rightMargin: 11
            anchors.topMargin: 16
            height: 36

            Text {
                id: titleText

                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                color: chat.currentTokens.colors.textColor
                font.family: "Inter"
                font.pixelSize: 24
                font.weight: Font.Normal
                text: qsTr("Чат")
                textFormat: Text.PlainText
            }

            Rectangle {
                id: closeButton

                width: 28
                height: 28
                radius: 6
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                color: closeMouseArea.containsMouse
                    ? chat.currentTokens.colors.borderColor
                    : "transparent"

                Behavior on color { ColorAnimation { duration: 150 } }

                Shape {
                    id: closeIcon
                    width: 14
                    height: 14
                    anchors.centerIn: parent
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: chat.currentTokens.colors.textColor
                        strokeColor: "transparent"
                        strokeWidth: 0
                        fillRule: ShapePath.WindingFill

                        PathSvg {
                            path: "M1.4 14L0 12.6L5.6 7L0 1.4L1.4 0L7 5.6L12.6 0L14 1.4L8.4 7L14 12.6L12.6 14L7 8.4L1.4 14Z"
                        }
                    }
                }

                MouseArea {
                    id: closeMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: chat.closeRequested()
                }
            }
        }

    ListView {
        id: messagesList

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: headerBar.bottom
        anchors.bottom: chatBox.top
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.topMargin: 24
        anchors.bottomMargin: 16

        spacing: 12
        clip: true
        model: chat.chatController.messages

        function scrollToEnd() {
            if (visible)
                positionViewAtEnd()
        }

        onCountChanged: Qt.callLater(scrollToEnd)
        onVisibleChanged: Qt.callLater(scrollToEnd)

        delegate: Item {
            id: messageDelegate

            required property bool isOwn
            required property string text
            required property string username

            width: messagesList.width
            height: bubble.height

            readonly property bool isOutgoing: isOwn

            Rectangle {
                id: bubble

                width: Math.min(parent.width * 0.78, bubbleText.implicitWidth + 24)
                height: Math.max(22, bubbleText.implicitHeight + 12)
                radius: 12

                anchors.right: isOutgoing ? parent.right : undefined
                anchors.left: isOutgoing ? undefined : parent.left

                color: isOutgoing
                    ? chat.currentTokens.colors.primaryColor
                    : chat.currentTokens.colors.borderColor

                Text {
                    id: bubbleText

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12

                    color: chat.currentTokens.colors.textColor
                    font.family: "Parkinsans"
                    font.letterSpacing: 0.10
                    font.pixelSize: 14
                    font.weight: Font.Light
                    lineHeight: 20
                    lineHeightMode: Text.FixedHeight
                    text: messageDelegate.isOwn ? messageDelegate.text
                        : "[" + messageDelegate.username + "]: " + messageDelegate.text
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                }
            }
        }
    }

    Chat_Box {
        id: chatBox

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.bottomMargin: 16

        isDarkMode: chat.isDarkMode
        clip: true

        onSendRequested: function(msgText) {
            if (chat.chatController.sendMessage(msgText))
                chatBox.clearInput()
        }
    }
}
