import QtQuick

Rectangle {
    id: monitorIcon

    enum States { States_Default, States_Active }

    property bool isDarkMode: false
    property int currentStates: MonitorIcon.States.States_Default

    width: 20
    height: 20
    color: "transparent"

    Monitor_1 {
        id: monitorOn

        anchors.fill: parent
        clip: true
        isDarkMode: monitorIcon.isDarkMode
        icon_ShapePath0StrokeWidth: 1.67
        visible: monitorIcon.currentStates === MonitorIcon.States.States_Default
    }

    Monitor {
        id: monitor

        anchors.fill: parent
        clip: true
        isDarkMode: monitorIcon.isDarkMode
        icon_ShapePath0StrokeWidth: 1.67
        visible: monitorIcon.currentStates === MonitorIcon.States.States_Active
    }
}