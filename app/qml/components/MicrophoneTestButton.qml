import QtQuick
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: microphoneTestButton

    enum Property_1 { Property_1_Default, Property_1_Active}

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property int currentProperty_1: MicrophoneTestButton.Property_1.Property_1_Default

    signal clicked()

    width: 177
    height: 40
    radius: 4
    clip: true

    color: currentTokens.colors.primaryColor
    Behavior on color { ColorAnimation { duration: 150 } }


    Text {
            id: label

            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10

            color: microphoneTestButton.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 14
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: microphoneTestButton.currentProperty_1 === MicrophoneTestButton.Property_1.Property_1_Active
                ? qsTr("Остановить проверку")
                : qsTr("Проверить микрофон")
            textFormat: Text.PlainText
            elide: Text.ElideRight
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: microphoneTestButton.clicked()
        }
}