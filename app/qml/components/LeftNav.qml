import QtQuick
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: leftNav

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode
    property string currentTab: "profile"

    signal tabSelected(string tab)
    signal backRequested()

    readonly property var navItems: [
            { key: "profile", title: qsTr("Профиль") },
            { key: "sound", title: qsTr("Звук") },
            { key: "camera", title: qsTr("Камера") }
        ]

    width: Math.min(255, Math.max(180, parent ? parent.width * 0.32 : 255))
    height: parent ? parent.height : 700

    radius: 12
    clip: true

    color: leftNav.currentTokens.colors.primaryColor
    border.width: 1
    border.color: leftNav.currentTokens.colors.borderColor

    Rectangle {
        id: backButton
        width: 28
        height: 28
        radius: 6
        z: 2

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.top: parent.top
        anchors.topMargin: 18

        color: "transparent"

        Text {
            anchors.centerIn: parent
            text: "←"
            font.family: "Inter"
            font.pixelSize: 18
            color: leftNav.currentTokens.colors.textColor
        }

        MouseArea {
            id: backMouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: leftNav.backRequested()
        }
    }

    Text {
        id: titleText

        height: 29
        width: Math.max(80, parent.width - backButton.width - 36)

        anchors.left: backButton.right
        anchors.leftMargin: 8
        anchors.top: parent.top
        anchors.topMargin: 17

        color: leftNav.currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 24
        elide: Text.ElideRight
        font.weight: Font.Normal
        horizontalAlignment: Text.AlignLeft
        text: qsTr("Настройки")
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignTop
        z: 2
    }

    Column {
        id: tabsColumn

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.top: parent.top
        anchors.topMargin: 62
        z: 2

        spacing: 10

        Repeater {
            model: leftNav.navItems

            delegate: MainButton_Light {
                width: tabsColumn.width

                isDarkMode: leftNav.isDarkMode
                labelText: modelData.title
                labelColor: leftNav.currentTokens.colors.textColor
                labelWidth: Math.min(180, width - 24)
                mainButton_LightColor: leftNav.currentTokens.colors.primaryColor

                Rectangle {
                    anchors.fill: parent
                    z: -1
                    radius: 4
                    color: leftNav.currentTokens.colors.primaryColor
                    border.width: 1
                    border.color: leftNav.currentTab === modelData.key
                        ? leftNav.currentTokens.colors.subtextColor
                        : leftNav.currentTokens.colors.textColor
                }

                onClicked: {
                    leftNav.currentTab = modelData.key
                    leftNav.tabSelected(modelData.key)
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: currentTokens.colors.panelColor
        opacity: 0.50
        z: 1
    }
}