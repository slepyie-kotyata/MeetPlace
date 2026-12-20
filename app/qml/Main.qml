import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import "screens"
import QtQuick.VirtualKeyboard

ApplicationWindow {
    id: window
    width: 800
    height: 600
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: qsTr("MeetPlace")
    property bool lightMode: Application.styleHints.colorScheme === Qt.Light
    property bool isDarkMode: false
    property string previousScreen: "screens/HomeAppWindow.qml"
    property bool returnToMeeting: false

    function openSettingsTab(tab) {
        const current = String(screenLoader.source)
        if (!current.endsWith("SettingsProfile.qml") &&
            !current.endsWith("SettingsCamera.qml") &&
            !current.endsWith("SettingsSound.qml")) {
            window.previousScreen = screenLoader.source
        }
        if (tab === "profile") {
            screenLoader.source = "screens/settings/SettingsProfile.qml"
        } else if (tab === "camera") {
            screenLoader.source = "screens/settings/SettingsCamera.qml"
        } else {
            screenLoader.source = "screens/settings/SettingsSound.qml"
        }
    }

    Loader {
        id: screenLoader
        anchors.fill: parent
        source: "screens/AuthAppWindow.qml"

        onItemChanged: {
            if (!item) return

            if (item.hasOwnProperty("isDarkMode")) {
                item.isDarkMode = window.isDarkMode
            }

            if (item.registrationCompleted) {
                            item.registrationCompleted.connect(function(email, password) {
                                screenLoader.setSource("screens/AuthAppWindow.qml", {
                                    "demoEmail": email,
                                    "demoPassword": password,
                                    "isDarkMode": item.isDarkMode
                                })
                            })
                        }

            if (item.loginPageRequested) {
                item.loginPageRequested.connect(function() {
                    screenLoader.setSource("screens/AuthAppWindow.qml", {
                        "isDarkMode": item.isDarkMode
                    })
                })
            }

            if (item.registrationPageRequested) {
                item.registrationPageRequested.connect(function() {
                    screenLoader.setSource("screens/RegAppWindow.qml", {
                        "isDarkMode": item.isDarkMode
                    })
                })
            }

            if (item.logoutRequested) {
                item.logoutRequested.connect(function() {
                    screenLoader.setSource("screens/AuthAppWindow.qml", {
                        "isDarkMode": item.isDarkMode
                    })
                })
            }

            if (item.loginRequested) {
                item.loginRequested.connect(function() {
                    screenLoader.source = "screens/HomeAppWindow.qml"
                })
            }
            if (item.openSettingsRequested) {
                item.openSettingsRequested.connect(function(tab) {
                    window.returnToMeeting = Boolean(item.isMeetingOpen)
                    window.openSettingsTab(tab)
                })
            }
            if (item.tabSelected) {
                item.tabSelected.connect(function(tab) {
                    window.openSettingsTab(tab)
                })
            }
            if (item.backRequested) {
                item.backRequested.connect(function() {
                    screenLoader.source = window.previousScreen
                })
            }
            if (item.hasOwnProperty("isMeetingOpen") && window.returnToMeeting) {
                item.isMeetingOpen = true
                window.returnToMeeting = false
            }
        }
    }

    Binding {
        target: screenLoader.item
        property: "isDarkMode"
        value: window.isDarkMode
        when: screenLoader.item !== null && screenLoader.item.hasOwnProperty("isDarkMode")
    }

    Connections {
        target: screenLoader.item
        ignoreUnknownSignals: true
        function onIsDarkModeChanged() {
            if (screenLoader.item && screenLoader.item.hasOwnProperty("isDarkMode")) {
                window.isDarkMode = screenLoader.item.isDarkMode
            }
        }
    }

    InputPanel {
        id: inputPanel
        z: 99
        y: window.height
        width: window.width

        states: State {
            name: "visible"
            when: inputPanel.active
            PropertyChanges {
                inputPanel.y: window.height - inputPanel.height
            }
        }
        transitions: Transition {
            from: ""
            to: "visible"
            reversible: true
            NumberAnimation {
                properties: "y"
                easing.type: Easing.InOutQuad
            }
        }
    }
}