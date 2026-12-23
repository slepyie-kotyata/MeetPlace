import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import QtQml.Models
import MeetPlace.Core 1.0
import "../components"
import "../theme/DesignTokens" as Tokens

Rectangle {
    id: videoCallScreen

    anchors.fill: parent
    clip: true

    property bool isDarkMode: false
    property string activeSidePanel: "" // "", "chat", "members"

    readonly property var currentTokens:
        isDarkMode ? Tokens.Dark_mode : Tokens.Light_mode

    color: currentTokens.colors.backgroundColor

    readonly property int participantCount: 1 + remoteParticipants.count

    Instantiator {
        id: remoteParticipants
        model: Call.participants
        delegate: QtObject {
            required property string peerId
            required property string name
            required property bool isMicOn
            required property bool isSpeaking
            required property bool isCameraOn
        }
    }

    Connections {
        target: Call
        function onErrorOccurred(code, message) {
            callError.message = message
            callError.isChatError = false
            callError.canRetry = code === "turn_credentials_error"
                || code === "turn_connection_error" || code === "peer_error"
            callError.open()
        }
    }

    Connections {
        target: Call.chat
        function onErrorOccurred(message, peerId) {
            if (callError.visible && !callError.isChatError)
                return
            callError.message = message
            callError.isChatError = true
            callError.canRetry = false
            callError.open()
        }
    }

    Dialog {
        id: callError

        property string message: ""
        property bool canRetry: false
        property bool isChatError: false

        anchors.centerIn: parent

        width: Math.min(400, videoCallScreen.width - 32)
        height: contentColumn.implicitHeight + 40

        modal: true
        padding: 20
        closePolicy: Popup.NoAutoClose

        background: Rectangle {
            color: videoCallScreen.currentTokens.colors.panelColor
            radius: 12
            border.color: videoCallScreen.currentTokens.colors.borderColor
            border.width: 1
        }

        contentItem: ColumnLayout {
            id: contentColumn

            spacing: 16

            Label {
                text: callError.isChatError ? qsTr("Ошибка чата") : qsTr("Ошибка звонка")

                Layout.fillWidth: true

                color: videoCallScreen.currentTokens.colors.textColor
                font.family: "Inter"
                font.pixelSize: 20
                font.weight: Font.Medium

                wrapMode: Text.Wrap
            }

            Label {
                text: callError.message
                textFormat: Text.PlainText

                Layout.fillWidth: true

                color: videoCallScreen.currentTokens.colors.subtextColor
                font.family: "Inter"
                font.pixelSize: 14

                wrapMode: Text.Wrap
            }

            Item {
                Layout.fillWidth: true
                height: 4
            }

            RowLayout {
                Layout.fillWidth: true

                Item {
                    Layout.fillWidth: true
                }

                CallErrorButton {
                    text: callError.canRetry ? qsTr("Отмена") : qsTr("Понятно")
                    onClicked: {
                        callError.close()
                        if (!callError.isChatError && !Call.roomJoined)
                            videoCallScreen.leaveMeetingRequested()
                    }
                }

                CallErrorButton {
                    text: qsTr("Повторить")
                    visible: callError.canRetry
                    onClicked: {
                        callError.close()
                        Call.joinRoom(Call.roomId)
                    }
                }
            }
        }
    }

    component CallErrorButton: Button {
        id: errorButton

        Layout.preferredWidth: 100
        Layout.preferredHeight: 44

        contentItem: Text {
            text: errorButton.text

            font.family: "Inter"
            font.pixelSize: 14
            font.weight: Font.Medium

            color: videoCallScreen.currentTokens.colors.textColor

            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            radius: 8
            color: errorButton.hovered
                ? Qt.lighter(videoCallScreen.currentTokens.colors.primaryColor, 1.08)
                : videoCallScreen.currentTokens.colors.primaryColor
        }
    }

    readonly property real gridSpacing: 12

    readonly property real minCardWidth: 160
    readonly property real minCardHeight: 80

    readonly property real minAspectRatio: 1.35
    readonly property real maxAspectRatio: 2.1

    readonly property real maxCardWidth: 640
    readonly property real maxCardHeight: 360

    readonly property int minColumns: 2
    readonly property int minRows: 2
    readonly property int maxColumns: 3
    readonly property int maxRows: 3

    property int currentPage: 0

    readonly property int safeParticipantCount:
        Math.max(1, participantCount)

    readonly property int maxGridCapacity: maxColumns * maxRows

    readonly property int screenCapacity: Math.max(
        1,
        Math.min(maxGridCapacity, capacityColumns * capacityRows)
    )

    readonly property int pageCount:
        Math.max(1, Math.ceil(safeParticipantCount / screenCapacity))

    readonly property int currentPageTotal: Math.max(
        1,
        Math.min(
            screenCapacity,
            safeParticipantCount - currentPage * screenCapacity
        )
    )

    readonly property int visibleParticipantCount:
        Math.min(currentPageTotal, capacityColumns * capacityRows)

    readonly property real paginationReservedHeight: pageCount > 1 ? 44 : 0

    readonly property real availableGridWidth:
        Math.max(0, videoGrid.width)

    readonly property real availableGridHeight:
        Math.max(0, videoGrid.height - paginationReservedHeight)

    readonly property int capacityColumns: Math.max(
        minColumns,
        Math.min(
            maxColumns,
            Math.floor((availableGridWidth + gridSpacing) / (minCardWidth + gridSpacing))
        )
    )

    readonly property int capacityRows: Math.max(
        minRows,
        Math.min(
            maxRows,
            Math.floor((availableGridHeight + gridSpacing) / (minCardHeight + gridSpacing))
        )
    )

    readonly property int gridColumns: Math.max(
        1,
        Math.min(capacityColumns, visibleParticipantCount)
    )

    readonly property int visibleRows: Math.max(
        1,
        Math.min(
            capacityRows,
            Math.ceil(visibleParticipantCount / gridColumns)
        )
    )

    readonly property real maxAllowedCellWidth: {
        if (gridColumns <= 0 || availableGridWidth <= 0)
            return minCardWidth
        const byWidth = (availableGridWidth - (gridColumns - 1) * gridSpacing) / gridColumns
        const byHeightLimit = maxAllowedCellHeight * maxAspectRatio
        return Math.min(maxCardWidth, byWidth, byHeightLimit)
    }

    readonly property real maxAllowedCellHeight: {
        if (visibleRows <= 0 || availableGridHeight <= 0)
            return minCardHeight
        const byHeight = (availableGridHeight - (visibleRows - 1) * gridSpacing) / visibleRows
        return Math.min(maxCardHeight, byHeight)
    }

    readonly property real participantCellWidth: {
        if (gridColumns <= 0 || availableGridWidth <= 0)
            return minCardWidth
        const raw = (availableGridWidth - (gridColumns - 1) * gridSpacing) / gridColumns
        return Math.max(minCardWidth, Math.min(maxAllowedCellWidth, raw))
    }

    readonly property real participantCellHeight: {
        if (visibleRows <= 0 || availableGridHeight <= 0)
            return minCardHeight
        const raw = (availableGridHeight - (visibleRows - 1) * gridSpacing) / visibleRows
        const minByAspect = participantCellWidth / maxAspectRatio
        const maxByAspect = participantCellWidth / minAspectRatio
        return Math.max(minCardHeight, minByAspect, Math.min(maxAllowedCellHeight, maxByAspect, raw))
    }

    readonly property int maxCardsInAnyRow:
        Math.min(gridColumns, visibleParticipantCount)

    readonly property real participantGridWidth:
        maxCardsInAnyRow * participantCellWidth
        + Math.max(0, maxCardsInAnyRow - 1) * gridSpacing

    readonly property real participantGridHeight:
        visibleRows * participantCellHeight
        + Math.max(0, visibleRows - 1) * gridSpacing

    function toggleSidePanel(panelName) {
        if (activeSidePanel === panelName) {
            activeSidePanel = ""
        } else {
            activeSidePanel = panelName
        }
    }

    readonly property real callBarRightEdge:
            (videoCallScreen.width + callBar.width) / 2

    readonly property bool canExtendDrawerToBottom:
            videoCallScreen.width - sideDrawer.targetWidth >= callBarRightEdge + 12

    onPageCountChanged: {
        if (currentPage > pageCount - 1) {
            currentPage = Math.max(0, pageCount - 1)
        }
    }

    signal leaveMeetingRequested()
    signal openSettingsRequested(string initialTab)

    Rectangle {
        id: infoBar

        height: 72

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
        }

        clip: true
        color: videoCallScreen.currentTokens.colors.primaryColor

        ControlsButton {
            id: controlsButton

            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            z: 2

            enabled: true
            isDarkMode: videoCallScreen.isDarkMode
            onClicked: videoCallScreen.openSettingsRequested("sound")
        }
        Rectangle {
            anchors.fill: parent
            color: currentTokens.colors.panelColor
            opacity: 0.50
            z: 1
        }
    }

    Item {
            id: sideDrawer

            readonly property real maxAllowedDrawerWidth:
                Math.max(180, videoCallScreen.width - 20 - minColumns * minCardWidth - (minColumns - 1) * gridSpacing - 12)

            readonly property real preferredWidth:
                Math.min(352, Math.max(210, videoCallScreen.width * 0.32))

            readonly property real targetWidth:
                videoCallScreen.activeSidePanel !== ""
                    ? Math.min(preferredWidth, maxAllowedDrawerWidth)
                    : 0

            width: targetWidth
            clip: true
            visible: width > 0

            anchors {
                right: parent.right
                top: infoBar.bottom
                topMargin: 12
                bottom: videoCallScreen.canExtendDrawerToBottom ? parent.bottom : callBar.top
                bottomMargin: videoCallScreen.canExtendDrawerToBottom ? 20 : 12
            }

            Behavior on width {
                NumberAnimation {
                    duration: 240
                    easing.type: Easing.InOutQuad
                }
            }

            Chat {
                id: chatDrawer

                anchors.fill: parent
                chatController: Call.chat
                isDarkMode: videoCallScreen.isDarkMode
                visible: videoCallScreen.activeSidePanel === "chat"
                onCloseRequested: videoCallScreen.activeSidePanel = ""
            }

            Room_members {
                id: membersDrawer

                anchors.fill: parent
                isDarkMode: videoCallScreen.isDarkMode
                visible: videoCallScreen.activeSidePanel === "members"
                onCloseRequested: videoCallScreen.activeSidePanel = ""
                myName: Auth.username
            }
        }

    Rectangle {
        id: videoGrid

        anchors {
            left: parent.left
            right: sideDrawer.left
            top: infoBar.bottom
            bottom: callBar.top

            leftMargin: 20
            rightMargin: videoCallScreen.activeSidePanel !== "" ? 12 : 20
            topMargin: 20
            bottomMargin: 12
        }

        clip: true
        color: "transparent"

        Column {
            id: participantGrid

            anchors {
                horizontalCenter: parent.horizontalCenter
                verticalCenter: parent.verticalCenter
                verticalCenterOffset: -videoCallScreen.paginationReservedHeight / 2
            }

            width: videoCallScreen.participantGridWidth
            height: videoCallScreen.participantGridHeight
            spacing: videoCallScreen.gridSpacing

            Repeater {
                model: videoCallScreen.visibleRows

                delegate: Item {
                    id: rowContainer

                    readonly property int rowIndex: index
                    readonly property int remainingParticipants:
                        videoCallScreen.visibleParticipantCount - rowIndex * videoCallScreen.gridColumns

                    readonly property int rowCount:
                        Math.max(0, Math.min(videoCallScreen.gridColumns, remainingParticipants))

                    width: videoCallScreen.participantGridWidth
                    height: videoCallScreen.participantCellHeight

                    Row {
                        anchors.centerIn: parent
                        spacing: videoCallScreen.gridSpacing
                        height: parent.height

                        Repeater {
                            model: rowContainer.rowCount

                            delegate: ParticipantCard {
                                id: participantCard

                                readonly property int participantIndex:
                                    videoCallScreen.currentPage * videoCallScreen.screenCapacity
                                    + rowContainer.rowIndex * videoCallScreen.gridColumns
                                    + index

                                readonly property bool isLocal: participantIndex === 0
                                readonly property QtObject remoteParticipant: !isLocal && participantIndex <= remoteParticipants.count
                                    ? remoteParticipants.objectAt(participantIndex - 1) : null
                                readonly property string remoteId: remoteParticipant ? remoteParticipant.peerId : ""
                                property string attachedRemoteId: ""
                                property bool remoteVideoAvailable: false
                                function updateVideoOutput() {
                                    if (attachedRemoteId !== "")
                                        CallMedia.detachRemoteVideoOutput(attachedRemoteId, videoSink)
                                    attachedRemoteId = remoteId
                                    remoteVideoAvailable = remoteId !== "" && CallMedia.remoteVideoAvailableForPeer(remoteId)
                                    if (remoteId !== "")
                                        CallMedia.attachRemoteVideoOutput(remoteId, videoSink)
                                }
                                onRemoteIdChanged: updateVideoOutput()
                                onIsLocalChanged: {
                                    if (isLocal)
                                        CallMedia.attachVideoOutput(true, videoSink)
                                }
                                isDarkMode: videoCallScreen.isDarkMode
                                userName: isLocal ? qsTr("Вы") : (remoteParticipant?.name || qsTr("Собеседник"))
                                microphoneMuted: isLocal ? !Call.micEnabled : !remoteParticipant?.isMicOn
                                _currentState: !microphoneMuted && (isLocal ? Call.speaking : remoteParticipant?.isSpeaking)
                                    ? ParticipantCard.State_1.State_1_Speaking : ParticipantCard.State_1.State_1_Default
                                videoVisible: isLocal ? CallMedia.localVideoAvailable : remoteVideoAvailable
                                width: videoCallScreen.participantCellWidth
                                height: videoCallScreen.participantCellHeight
                                Component.onCompleted: {
                                    if (isLocal)
                                        CallMedia.attachVideoOutput(true, videoSink)
                                    else
                                        updateVideoOutput()
                                }
                                Component.onDestruction: {
                                    if (attachedRemoteId !== "")
                                        CallMedia.detachRemoteVideoOutput(attachedRemoteId, videoSink)
                                }
                                Connections {
                                    target: CallMedia
                                    function onRemotePeerVideoAvailableChanged(peerId, available) {
                                        if (peerId === participantCard.remoteId)
                                            participantCard.remoteVideoAvailable = available
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Row {
            id: pagination

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4

            spacing: 10
            visible: videoCallScreen.pageCount > 1

            Rectangle {
                width: 36
                height: 36
                radius: 6
                color: "transparent"
                opacity: videoCallScreen.currentPage > 0 ? 1.0 : 0.35

                Text {
                    anchors.centerIn: parent
                    text: "‹"
                    font.pixelSize: 26
                    font.bold: true
                    color: videoCallScreen.currentTokens.colors.primaryColor
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: videoCallScreen.currentPage > 0
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: videoCallScreen.currentPage--
                }
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 12

                Repeater {
                    model: videoCallScreen.pageCount

                    delegate: Rectangle {
                        readonly property bool isCurrent: index === videoCallScreen.currentPage
                        width: isCurrent ? 10 : 8
                        height: isCurrent ? 10 : 8
                        radius: width / 2
                        anchors.verticalCenter: parent.verticalCenter
                        color: isCurrent
                            ? videoCallScreen.currentTokens.colors.primaryColor
                            : videoCallScreen.currentTokens.colors.subtextColor

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: videoCallScreen.currentPage = index
                        }
                    }
                }
            }

            Rectangle {
                width: 36
                height: 36
                radius: 6
                color: "transparent"
                opacity: videoCallScreen.currentPage < videoCallScreen.pageCount - 1 ? 1.0 : 0.35

                Text {
                    anchors.centerIn: parent
                    text: "›"
                    font.pixelSize: 26
                    font.bold: true
                    color: videoCallScreen.currentTokens.colors.primaryColor
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: videoCallScreen.currentPage < videoCallScreen.pageCount - 1
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: videoCallScreen.currentPage++
                }
            }
        }
    }

    Rectangle {
            id: callBar

            height: 88
            width: Math.min(parent.width - 40, callControls.implicitWidth + 48)

            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: 20
            }

            clip: true
            color: videoCallScreen.currentTokens.colors.panelColor
            radius: 12

            Row {
                id: callControls

                anchors.centerIn: parent
                spacing: 12

                ControlsButtonCallBar {
                    id: micButton
                    onClicked: Call.toggleMic()
                    isDarkMode: videoCallScreen.isDarkMode

                    iconComponent: Component {
                        MicIcon {
                            isDarkMode: videoCallScreen.isDarkMode
                            currentState: !Call.micEnabled ? MicIcon.State_1.State_1_Muted
                                : Call.speaking ? MicIcon.State_1.State_1_Speaking : MicIcon.State_1.State_1_Active
                        }
                    }
                }

                ControlsButtonCallBar {
                    id: cameraButton
                    onClicked: Call.toggleCamera()
                    isDarkMode: videoCallScreen.isDarkMode

                    iconComponent: Component {
                        VideoIcon {
                            isDarkMode: videoCallScreen.isDarkMode
                            _currentState: Call.cameraEnabled ? VideoIcon.State_1.State_1_Active : VideoIcon.State_1.State_1_Muted
                        }
                    }
                }

                ControlsButtonCallBar {
                    id: monitorButton
                    enabled: false
                    isDarkMode: videoCallScreen.isDarkMode

                    iconComponent: Component {
                        MonitorIcon { isDarkMode: videoCallScreen.isDarkMode }
                    }
                }

                ControlsButtonCallBar {
                    id: messageButton
                    isDarkMode: videoCallScreen.isDarkMode
                    onClicked: videoCallScreen.toggleSidePanel("chat")

                    iconComponent: Component {
                        Message_square { isDarkMode: videoCallScreen.isDarkMode }
                    }
                }

                ControlsButtonCallBar {
                    id: usersButton
                    isDarkMode: videoCallScreen.isDarkMode
                    onClicked: videoCallScreen.toggleSidePanel("members")

                    iconComponent: Component {
                        UsersIcon { isDarkMode: videoCallScreen.isDarkMode }
                    }
                }

                ControlsButtonCallBar {
                    id: addUserButton
                    isDarkMode: videoCallScreen.isDarkMode
                    enabled: Call.roomJoined && Call.roomId !== ""
                    onClicked: {
                        if (Call.copyRoomCode())
                            copyConfirmation.show(qsTr("Код комнаты скопирован"), 2000)
                    }

                    ToolTip {
                        id: copyConfirmation
                        x: (addUserButton.width - width) / 2
                        y: -height - 8
                        font.family: "Inter"
                        font.pixelSize: 12
                        contentItem: Text {
                            text: copyConfirmation.text
                            font: copyConfirmation.font
                            color: videoCallScreen.currentTokens.colors.textColor
                        }
                        background: Rectangle {
                            radius: 8
                            color: videoCallScreen.currentTokens.colors.panelColor
                            border.color: videoCallScreen.currentTokens.colors.borderColor
                        }
                    }

                    iconComponent: Component {
                        User_plus { isDarkMode: videoCallScreen.isDarkMode }
                    }
                }

                ControlsButtonCallBar {
                    id: leaveButton
                    isDarkMode: videoCallScreen.isDarkMode

                    onClicked: videoCallScreen.leaveMeetingRequested()
                    iconComponent: Component {
                        PhoneOffIcon { isDarkMode: videoCallScreen.isDarkMode }
                    }
                }
            }
        }
}
