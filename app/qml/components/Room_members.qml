import QtQuick
import QtQuick.Shapes
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: roomMembers

    property bool isDarkMode: false
    readonly property var currentTokens: isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    signal closeRequested()

    width: 352
    height: 952
    topLeftRadius: 12
    bottomLeftRadius: 12
    clip: true

    color: roomMembers.currentTokens.colors.primaryColor

    Behavior on color { ColorAnimation { duration: 200 } }

    ListModel {
        id: membersModel

        ListElement {
            nickname: "Nicname"
            micActive: true
            camActive: true
        }
        ListElement {
            nickname: "Nicname"
            micActive: true
            camActive: true
        }
        ListElement {
            nickname: "Nicname"
            micActive: true
            camActive: true
        }
        ListElement {
            nickname: "Nicname"
            micActive: true
            camActive: true
        }
    }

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

            color: roomMembers.currentTokens.colors.textColor
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.Normal
            text: qsTr("Участники")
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
                ? roomMembers.currentTokens.colors.borderColor
                : "transparent"

            Behavior on color { ColorAnimation { duration: 150 } }

            Shape {
                width: 14
                height: 14
                anchors.centerIn: parent
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: roomMembers.currentTokens.colors.textColor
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
                onClicked: roomMembers.closeRequested()
            }
        }
    }

    ListView {
        id: membersList

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: headerBar.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 11
        anchors.rightMargin: 16
        anchors.topMargin: 38
        anchors.bottomMargin: 16

        spacing: 12
        clip: true
        model: membersModel

        delegate: Rectangle {
            width: membersList.width
            height: 52
            radius: 12
            color: roomMembers.currentTokens.colors.backgroundColor

            readonly property string initialLetter: {
                const trimmed = (model.nickname || "").trim()
                return trimmed.length > 0 ? trimmed.charAt(0).toUpperCase() : "?"
            }

            Rectangle {
                id: avatarBadge

                width: 40
                height: 40
                radius: 20
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 16

                color: roomMembers.currentTokens.colors.borderColor

                Text {
                    anchors.centerIn: parent
                    text: initialLetter
                    color: roomMembers.currentTokens.colors.textColor
                    font.family: "Inter"
                    font.pixelSize: 16
                    font.weight: Font.Medium
                    textFormat: Text.PlainText
                }
            }

            Text {
                id: memberName

                anchors.left: avatarBadge.right
                anchors.right: mediaRow.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 16
                anchors.rightMargin: 8

                color: roomMembers.currentTokens.colors.textColor
                font.family: "SF Pro"
                font.letterSpacing: -0.31
                font.pixelSize: 16
                font.weight: Font.Normal
                lineHeight: 21
                lineHeightMode: Text.FixedHeight
                text: qsTr(model.nickname)
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }

            Row {
                id: mediaRow

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.rightMargin: 12
                spacing: 8

                Item {
                                    id: micStatus
                                    width: 20
                                    height: 20

                                    Shape {
                                        width: 14
                                        height: 18
                                        anchors.centerIn: parent
                                        preferredRendererType: Shape.CurveRenderer

                                        ShapePath {
                                            fillColor: "transparent"
                                            strokeColor: model.micActive
                                                ? roomMembers.currentTokens.colors.textColor
                                                : roomMembers.currentTokens.colors.subtextColor
                                            strokeWidth: 1.67
                                            capStyle: ShapePath.RoundCap
                                            joinStyle: ShapePath.RoundJoin

                                            PathSvg {
                                                path: "M7 1a2.5 2.5 0 0 0-2.5 2.5v5a2.5 2.5 0 0 0 5 0v-5A2.5 2.5 0 0 0 7 1zm-4.5 7.5a4.5 4.5 0 0 0 9 0M7 13v4m-3 0h6"
                                            }
                                        }

                                        ShapePath {
                                            fillColor: "transparent"
                                            strokeColor: !model.micActive
                                                ? roomMembers.currentTokens.colors.subtextColor
                                                : "transparent"
                                            strokeWidth: !model.micActive ? 1.67 : 0
                                            capStyle: ShapePath.RoundCap

                                            PathSvg {
                                                path: "M1.5 1.5l11 15"
                                            }
                                        }
                                    }
                                }
                Item {
                                    id: camStatus
                                    width: 20
                                    height: 20

                                    Shape {
                                        width: 18
                                        height: 14
                                        anchors.centerIn: parent
                                        preferredRendererType: Shape.CurveRenderer

                                        ShapePath {
                                            fillColor: "transparent"
                                            strokeColor: model.camActive
                                                ? (roomMembers.currentTokens.colors.greenColor
                                                   || roomMembers.currentTokens.colors.green
                                                   || roomMembers.currentTokens.colors.textColor)
                                                : roomMembers.currentTokens.colors.subtextColor
                                            strokeWidth: 1.67
                                            capStyle: ShapePath.RoundCap
                                            joinStyle: ShapePath.RoundJoin

                                            PathSvg {
                                                path: "M1 2.5A1.5 1.5 0 0 1 2.5 1h8A1.5 1.5 0 0 1 12 2.5v9a1.5 1.5 0 0 1-1.5 1.5h-8A1.5 1.5 0 0 1 1 11.5v-9zm11 2.7l4.5-2.7v9L12 8.8"
                                            }
                                        }

                                        ShapePath {
                                            fillColor: "transparent"
                                            strokeColor: !model.camActive
                                                ? roomMembers.currentTokens.colors.subtextColor
                                                : "transparent"
                                            strokeWidth: !model.camActive ? 1.67 : 0
                                            capStyle: ShapePath.RoundCap

                                            PathSvg {
                                                path: "M2 12.5L16 1.5"
                                            }
                                        }
                                    }
                                }
            }
        }
    }
}