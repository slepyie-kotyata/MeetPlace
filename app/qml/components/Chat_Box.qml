import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: chatBox

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property alias placeholderText: placeholder.text

    signal sendRequested(string text)
    signal attachRequested()

    width: 320
    height: 106
    radius: 16
    clip: true

    color: chatBox.currentTokens.colors.primaryColor
    border.width: 1
    border.color: chatBox.currentTokens.colors.subtextColor

    Behavior on color { ColorAnimation { duration: 200 } }
    Behavior on border.color { ColorAnimation { duration: 200 } }

    Text {
        id: placeholder

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16

        visible: messageInput.text.length === 0
        color: chatBox.currentTokens.colors.subtextColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        lineHeight: 22.4
        lineHeightMode: Text.FixedHeight
        text: qsTr("Напишите сообщение")
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
    }

    TextInput {
        id: messageInput

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: actionsRow.top
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.topMargin: 16
        anchors.bottomMargin: 8

        color: chatBox.currentTokens.colors.textColor
        selectionColor: chatBox.currentTokens.colors.panelColor
        selectedTextColor: chatBox.currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 16
        font.weight: Font.Normal
        wrapMode: TextInput.Wrap
        clip: true

        function submit() {
            const trimmed = messageInput.text.trim()
            if (trimmed.length === 0)
                return
            chatBox.sendRequested(trimmed)
            messageInput.text = ""
        }

        Keys.onReturnPressed: function(event) {
            if (!(event.modifiers & Qt.ShiftModifier)) {
                event.accepted = true
                submit()
            }
        }
    }

    Item {
        id: actionsRow

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.bottomMargin: 12
        height: 36

        Rectangle {
            id: attachButton

            width: 36
            height: 36
            radius: 8
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            color: attachMouseArea.containsMouse
                ? chatBox.currentTokens.colors.borderColor
                : "transparent"

            Behavior on color { ColorAnimation { duration: 150 } }

            Shape {
                width: 17
                height: 17
                anchors.centerIn: parent
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: "transparent"
                    strokeColor: chatBox.currentTokens.colors.textColor
                    strokeWidth: 2
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    PathSvg {
                        path: "M2.66667 16H14.3333C15.2538 16 16 15.2538 16 14.3333V2.66667C16 1.74619 15.2538 1 14.3333 1H2.66667C1.74619 1 1 1.74619 1 2.66667V14.3333C1 15.2538 1.74619 16 2.66667 16ZM2.66667 16L11.8333 6.83333L16 11M6.83333 5.58333C6.83333 6.27369 6.27369 6.83333 5.58333 6.83333C4.89298 6.83333 4.33333 6.27369 4.33333 5.58333C4.33333 4.89298 4.89298 4.33333 5.58333 4.33333C6.27369 4.33333 6.83333 4.89298 6.83333 5.58333Z"
                    }
                }
            }

            MouseArea {
                id: attachMouseArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: chatBox.attachRequested()
            }
        }

        Rectangle {
            id: sendButton

            readonly property bool hasText: messageInput.text.trim().length > 0

            width: 36
            height: 36
            radius: 18
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            color: hasText
                ? chatBox.currentTokens.colors.panelColor
                : chatBox.currentTokens.colors.borderColor
            border.width: 1
            border.color: chatBox.currentTokens.colors.subtextColor

            Behavior on color { ColorAnimation { duration: 150 } }

            Shape {
                width: 14
                height: 14
                anchors.centerIn: parent
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: "transparent"
                    strokeColor: sendButton.hasText
                        ? chatBox.currentTokens.colors.textColor
                        : chatBox.currentTokens.colors.subtextColor
                    strokeWidth: 2
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    PathSvg {
                        path: "M6.83333 12.6667V1M12.6667 6.83333L6.83333 1L1 6.83333"
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                enabled: sendButton.hasText
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: messageInput.submit()
            }
        }
    }
}