import QtQuick
import MeetPlace.Core
import "../../components"
import "../../theme/DesignTokens" as Tokens

Rectangle {
    id: settingsSound

    property bool isDarkMode: false
    property string mediaError: ""
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    // Нелинейная шкала даёт больше места для настройки тихих сигналов.
    function levelPosition(level: real): real {
        return Math.log(1 + 100 * level) / Math.log(101)
    }

    signal tabSelected(string tab)
    signal backRequested()

    anchors.fill: parent

    Component.onDestruction: AudioManager.stopMeter()
    Connections {
        target: AudioManager
        function onMediaErrorOccurred(code, message) { settingsSound.mediaError = message }
    }

    border.color: settingsSound.currentTokens.colors.borderColor
    border.width: 1
    clip: true
    color: settingsSound.currentTokens.colors.panelColor
    radius: 12

    LeftNav {
            id: leftNav

            width: Math.min(255, Math.max(180, settingsSound.width * 0.32))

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

        anchors.left: outputDeviceSelector.left
        anchors.top: outputDeviceSelector.bottom
        anchors.topMargin: 22

        height: 24.84
        width: 265

        value: AudioManager.outputVolume
        onMoved: AudioManager.outputVolume = value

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

            anchors.left: microphoneTestButton.left
            anchors.top: microphoneStatus.bottom
            anchors.topMargin: 20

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

        anchors.left: microphoneVolumeSlider.left
        anchors.top: thresholdSlider.bottom
        anchors.topMargin: 16

        clip: true
        currentProperty_1: AudioManager.metering ? MicrophoneTestButton.Property_1.Property_1_Active : MicrophoneTestButton.Property_1.Property_1_Default

        isDarkMode: settingsSound.isDarkMode
        onClicked: {
            settingsSound.mediaError = ""
            if (AudioManager.metering) AudioManager.stopMeter()
            else AudioManager.startMeter()
        }
    }

    Column {
        id: microphoneStatus

        anchors.left: microphoneTestButton.left
        anchors.top: microphoneTestButton.bottom
        anchors.topMargin: 8

        width: 265
        spacing: 8

        Text {
            width: parent.width

            text: !AudioManager.metering
                  ? qsTr("Проверка не запущена")
                  : AudioManager.inputThreshold === 0
                    ? qsTr("Фильтр выключен")
                    : AudioManager.inputLevel > AudioManager.inputThreshold
                      ? qsTr("Сигнал выше порога")
                      : qsTr("Сигнал ниже порога")

            color: settingsSound.currentTokens.colors.subtextColor

            font.family: "Inter"
            font.pixelSize: 12
        }

        Rectangle {
            id: microphoneMeter

            width: parent.width
            height: 8

            radius: 4
            clip: true

            color: settingsSound.currentTokens.colors.borderColor

            Rectangle {
                width: microphoneMeter.width * settingsSound.levelPosition(AudioManager.inputLevel)

                height: parent.height
                radius: 4

                color: AudioManager.inputLevel > (AudioManager.inputThreshold || 0.02)
                       ? settingsSound.currentTokens.colors.greenColor
                       : settingsSound.currentTokens.colors.subtextColor

                Behavior on width {
                    NumberAnimation {
                        duration: 100
                    }
                }
            }

            Rectangle {
                visible: AudioManager.inputThreshold > 0
                x: Math.min(parent.width - width, parent.width * settingsSound.levelPosition(AudioManager.inputThreshold))
                width: 2
                height: parent.height
                color: settingsSound.currentTokens.colors.textColor
            }
        }

        Text {
            width: parent.width

            text: qsTr("Уровень сигнала")
            color: settingsSound.currentTokens.colors.subtextColor

            font.family: "Inter"
            font.pixelSize: 11
        }

        Text {
            width: parent.width

            text: settingsSound.mediaError
            visible: text.length > 0

            color: settingsSound.currentTokens.colors.dangerColor

            font.family: "Inter"
            font.pixelSize: 12

            wrapMode: Text.Wrap
        }
    }

    ControlsSlider {
        id: microphoneVolumeSlider

        anchors.left: inputDeviceSelector.left
        anchors.top: inputDeviceSelector.bottom
        anchors.topMargin: 22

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

    Text {
        id: thresholdLabel
        anchors.left: microphoneVolumeSlider.left
        anchors.top: microphoneVolumeSlider.bottom
        anchors.topMargin: 12
        text: qsTr("Порог активации микрофона: %1").arg(AudioManager.inputThreshold === 0
            ? qsTr("выкл.") : qsTr("%1 %").arg((AudioManager.inputThreshold * 100).toLocaleString(Qt.locale(), 'f', 2)))
        color: settingsSound.currentTokens.colors.textColor
        font.family: "Inter"
        font.pixelSize: 12
    }

    ControlsSlider {
        id: thresholdSlider
        anchors.left: thresholdLabel.left
        anchors.top: thresholdLabel.bottom
        anchors.topMargin: 6
        width: microphoneVolumeSlider.width
        height: microphoneVolumeSlider.height
        from: 0
        to: 1
        stepSize: 0.01
        value: settingsSound.levelPosition(AudioManager.inputThreshold)
        onMoved: AudioManager.inputThreshold = (Math.pow(101, value) - 1) / 100
        grooveHeight: microphoneVolumeSlider.grooveHeight
        grooveRadius: microphoneVolumeSlider.grooveRadius
        grooveWidth: width
        grooveY: microphoneVolumeSlider.grooveY
        handleHeight: microphoneVolumeSlider.handleHeight
        handleRadius: microphoneVolumeSlider.handleRadius
        handleWidth: microphoneVolumeSlider.handleWidth
        isDarkMode: settingsSound.isDarkMode
    }

    Select_Field {
            id: inputDeviceSelector

            z: 10
            isDarkMode: settingsSound.isDarkMode

            width: 265

            anchors.left: leftNav.right
            anchors.leftMargin: 27
            anchors.top: setHeader.bottom
            anchors.topMargin: 16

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

        anchors.left: leftNav.right
        anchors.leftMargin: 22
        anchors.top: parent.top
        anchors.topMargin: 17

        color: "transparent"

        Text {
            anchors.fill: parent

            color: settingsSound.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal

            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignTop

            text: qsTr("Звук")
            textFormat: Text.PlainText
        }
    }
}
