import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import MeetPlace.Core 1.0
import "screens"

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

    readonly property url loginScreen: Qt.resolvedUrl("screens/AuthAppWindow.qml")
    readonly property url registrationScreen: Qt.resolvedUrl("screens/RegAppWindow.qml")

    Component.onCompleted: Auth.restoreSession()

    Connections {
        target: Auth

        function onStateChanged() {
            if (Auth.authenticated) {
                screenLoader.source = "screens/HomeAppWindow.qml"
            } else if (Auth.state === Auth.SignedOut &&
                       String(screenLoader.source) !== String(window.loginScreen) &&
                       String(screenLoader.source) !== String(window.registrationScreen)) {
                window.previousScreen = "screens/HomeAppWindow.qml"
                window.returnToMeeting = false
                screenLoader.source = window.loginScreen
            }
        }
    }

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
        source: window.loginScreen
        enabled: Auth.state !== Auth.LoggingOut

        onItemChanged: {
            if (!item) return

            if (item.hasOwnProperty("isDarkMode")) {
                item.isDarkMode = window.isDarkMode
            }

            if (item.registrationCompleted) {
                item.registrationCompleted.connect(function(email, password) {
                    Auth.registerUser(email, password)
                })
            }

            if (item.loginPageRequested) {
                item.loginPageRequested.connect(function() {
                    screenLoader.source = window.loginScreen
                })
            }

            if (item.registrationPageRequested) {
                item.registrationPageRequested.connect(function() {
                    screenLoader.source = window.registrationScreen
                })
            }

            if (item.logoutRequested) {
                item.logoutRequested.connect(function() {
                    Auth.logout()
                })
            }

            if (item.loginRequested) {
                item.loginRequested.connect(function() {
                    Auth.login(item.enteredEmail, item.enteredPassword)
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

}
