import QtQuick

Rectangle {
    id: monitorIcon

    enum States { States_Default, States_Active}

    property int currentStates: MonitorIcon.States.States_Default

    height: 20
    width: 20

    color: "transparent"

    Monitor_1 {
        id: monitorOn

        height: 20
        width: 20

        anchors.fill: parent

        clip: true
        icon_ShapePath0StrokeWidth: 1.67
        visible: true
    }
    Monitor {
        id: monitor

        anchors.fill: parent

        clip: true
        icon_ShapePath0StrokeWidth: 1.67
    }

    states: [
        State {
            name: "States=Default"
            when: monitorIcon.currentStates === MonitorIcon.States.States_Default
    
            PropertyChanges {
                monitor.visible: false
            }
        },
        State {
            name: "States=Active"
            when: monitorIcon.currentStates === MonitorIcon.States.States_Active
    
            PropertyChanges {
                monitorOn.visible: false
            }
        }
    ]
}