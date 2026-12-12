import QtQuick
import MeetPlace.Core
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsSound

    property bool isDarkMode: false
    property string mediaError: ""
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal tabSelected(string tab)
    signal backRequested()

    Component.onDestruction: AudioManager.stopMeter()
    Connections {
        target: AudioManager
        function onMediaErrorOccurred(code, message) { settingsSound.mediaError = message }
    }

    height: 700
    width: 900

    border.color: settingsSound.currentTokens.colors.borderColor
    border.width: 1
    clip: true
    color: settingsSound.currentTokens.colors.panelColor
    radius: 12

    LeftNav {
        id: leftNav
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        isDarkMode: settingsSound.isDarkMode
        currentTab: "sound"
        onTabSelected: function(tab) {
            settingsSound.tabSelected(tab)
        }
        onBackRequested: settingsSound.backRequested()
    }

    ControlsSlider {
        id: outputDeviceVolumeSlider
        value: AudioManager.outputVolume
        onMoved: AudioManager.outputVolume = value

        x: 282
        y: 372

        height: 24.84
        width: 265

        enabled: true
        grooveHeight: 8.28
        grooveRadius: 8.28
        grooveWidth: 265
        grooveY: 8.28
        handleHeight: 24.84
        handleRadius: 12.42
        handleWidth: 24.84

        isDarkMode: settingsSound.isDarkMode
    }

    Select_Field {
            id: outputDeviceSelector

            z: 10
            isDarkMode: settingsSound.isDarkMode

            width: 265

            anchors.left: parent.left
            anchors.leftMargin: 282
            anchors.top: parent.top
            anchors.topMargin: 275

            _currentState: Select_Field.State_1.State_1_Default
            chevron_downIcon_ShapePath0StrokeColor: settingsSound.currentTokens.colors.textColor
            currentValue_Type: Select_Field.Value_Type.Value_Type_Default
            description: "Description"
            error: "Error"
            has_Description: false
            has_Error: false
            has_Label: true
            label: qsTr("Динамик")
            labelColor: settingsSound.currentTokens.colors.textColor
            labelWidth: 266
            open: false
            selectBorderColor: settingsSound.currentTokens.colors.subtextColor
            selectColor: settingsSound.currentTokens.colors.backgroundColor
            selectWidth: 265
            items: AudioManager.audioOutputs
            itemsEnabled: true
            value: {
                const device = items.find(d => d.id === AudioManager.selectedOutputId) || items.find(d => d.isDefault)
                return device ? device.name : qsTr("Динамики не найдены")
            }
            onSelected: function(index) { AudioManager.selectOutput(items[index].id) }
            valueColor: settingsSound.currentTokens.colors.textColor
            valueWidth: 214
        }

    MicrophoneTestButton {
        id: microphoneTestButton

        anchors.left: parent.left
        anchors.leftMargin: 282
        anchors.top: parent.top
        anchors.topMargin: 208

        clip: true
        currentProperty_1: AudioManager.metering ? MicrophoneTestButton.Property_1.Property_1_Active : MicrophoneTestButton.Property_1.Property_1_Default
        inputLevel: AudioManager.inputLevel

        isDarkMode: settingsSound.isDarkMode
        onClicked: {
            settingsSound.mediaError = ""
            if (AudioManager.metering) AudioManager.stopMeter()
            else AudioManager.startMeter()
        }
    }

    ControlsSlider {
        id: microphoneVolumeSlider

        x: 282
        y: 156.58

        height: 24.84
        width: 265

        value: AudioManager.inputVolume
        onMoved: AudioManager.inputVolume = value
        grooveHeight: 8.28
        grooveRadius: 8.28
        grooveWidth: 265
        grooveY: 8.28
        handleHeight: 24.84
        handleRadius: 12.42
        handleWidth: 24.84

        isDarkMode: settingsSound.isDarkMode
    }

    Select_Field {
            id: inputDeviceSelector

            z: 10
            isDarkMode: settingsSound.isDarkMode

            width: 265

            anchors.left: parent.left
            anchors.leftMargin: 282
            anchors.top: parent.top
            anchors.topMargin: 60

            _currentState: Select_Field.State_1.State_1_Default
            chevron_downIcon_ShapePath0StrokeColor: settingsSound.currentTokens.colors.textColor
            currentValue_Type: Select_Field.Value_Type.Value_Type_Default
            description: "Description"
            error: "Error"
            has_Description: false
            has_Error: false
            has_Label: true
            label: qsTr("Микрофон")
            labelColor: settingsSound.currentTokens.colors.textColor
            labelWidth: 266
            open: false
            selectBorderColor: settingsSound.currentTokens.colors.subtextColor
            selectColor: settingsSound.currentTokens.colors.backgroundColor
            selectWidth: 265
            items: AudioManager.audioInputs
            itemsEnabled: true
            value: {
                const device = items.find(d => d.id === AudioManager.selectedInputId) || items.find(d => d.isDefault)
                return device ? device.name : qsTr("Микрофоны не найдены")
            }
            onSelected: function(index) { AudioManager.selectInput(items[index].id) }
            valueColor: settingsSound.currentTokens.colors.textColor
            valueWidth: 214
        }

    Text {
        anchors.left: microphoneTestButton.left
        anchors.top: microphoneTestButton.bottom
        anchors.topMargin: 4
        width: 265
        text: settingsSound.mediaError
        visible: text.length > 0
        textFormat: Text.PlainText
        font.family: "Inter"
        color: settingsSound.currentTokens.colors.dangerColor
        wrapMode: Text.Wrap
    }

    ThemeSwitch {
        id: themeSwitch

        width: 48
        height: 24

        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20

        checked: settingsSound.isDarkMode
        onToggled: {
            settingsSound.isDarkMode = checked
        }
    }

    Rectangle {
        id: setHeader

        height: 29
        width: 56

        anchors.left: parent.left
        anchors.leftMargin: 278
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            id: element

            height: 29
            width: 57

            anchors.left: parent.left
            anchors.top: parent.top

            color: settingsSound.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Звук")
            textFormat: Text.PlainText
            verticalAlignment: Text.AlignTop
        }
    }
}
