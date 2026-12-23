#include "CallController.h"
#include "auth/AuthClient.h"
#include "call/PeerManager.h"
#include "models/PeerModel.h"
#include "net/SignalClient.h"
#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrlQuery>
#include <qlogging.h>
#include <qnetworkaccessmanager.h>
#include <qobject.h>
#include <utility>

// ОСТАВЬ НАДЕЖДУ ВСЯК СЮДА ВХОДЯЩИЙ

namespace {
constexpr const char *WS_URL = "wss://meetplace.enjine.ru/ws";
}

enum class MessageType { Unknown = 0, Joined, PeerJoined, PeerLeft, StateChanged, Offer, Ice, Answer, Error };

static const QHash<QString, MessageType> typeMap = {
    {"joined", MessageType::Joined},
    {"peer-joined", MessageType::PeerJoined},
    {"peer-left", MessageType::PeerLeft},
    {"state-changed", MessageType::StateChanged},
    {"offer", MessageType::Offer},
    {"answer", MessageType::Answer},
    {"ice", MessageType::Ice},
    {"error", MessageType::Error},
};

CallController::CallController(AuthClient *authClient, QObject *parent)
    : CallController(QUrl(WS_URL), authClient, parent) {}

CallController::CallController(const QUrl &url, AuthClient *authClient, QObject *parent, const QUrl &roomUrl)
    : QObject(parent), signalingUrl(url), roomUrl(roomUrl), connState(Idle), micEnabled(false), cameraEnabled(false),
      authClient(authClient) {
    peerModel = new PeerModel(this);
    sigClient = new SignalClient(this);
    peerManager = new PeerManager(this);
    chatController = new ChatController(this);
    networkManager = new QNetworkAccessManager(this);

    if (authClient) {
        chatController->setUsername(authClient->username());
        connect(authClient, &AuthClient::profileChanged, this, [this] {
            if (this->authClient) {
                chatController->setUsername(this->authClient->username());
            }
        });
        connect(authClient, &AuthClient::sessionEnding, this, &CallController::leaveCall);
    }
    connect(sigClient, &SignalClient::socketDisconnected, this, &CallController::handleSocketDisconnected);
    connect(sigClient, &SignalClient::socketError, this, &CallController::handleError);
    connect(sigClient, &SignalClient::messageReceived, this, &CallController::handleMessage);
    connect(peerManager, &PeerManager::localDescriptionReady, this, &CallController::handleLocalDescriptionReady);
    connect(peerManager, &PeerManager::localIceCandidateReady, this, &CallController::handleLocalIceCandidateReady);
    connect(peerManager, &PeerManager::peerStateChanged, this, &CallController::handlePeerStateChanged);
    connect(peerManager, &PeerManager::peerError, this,
            [](const QString &peerId, const QString &detail) { qWarning() << "Peer error:" << peerId << detail; });
    connect(peerManager, &PeerManager::peerConnectionFailed, this, &CallController::handlePeerConnectionFailed);
    connect(peerManager, &PeerManager::peerClosing, chatController, &ChatController::removePeer);
};

void CallController::handleMessage(const QJsonObject &message) {
    QString typeStr = message.value("type").toString();
    QString id = message.value("peer_id").toString();
    QString name = message.value("name").toString();

    MessageType type = typeMap.value(typeStr, MessageType::Unknown);
    switch (type) {
    case MessageType::Joined: {
        handleJoined(message);
        break;
    }
    case MessageType::PeerJoined:
        handlePeerJoined(id, name, message);
        break;
    case MessageType::PeerLeft:
        handlePeerLeft(id, message);
        break;
    case MessageType::StateChanged: {
        handleStateChanged(id, message);
        break;
    }
    case MessageType::Offer:
        handleOffer(id, message);
        break;
    case MessageType::Answer:
        handleAnswer(id, message);
        break;
    case MessageType::Ice:
        handleIce(id, message);
        break;
    case MessageType::Error: {
        handleServerError(message);
        break;
    }
    case MessageType::Unknown:
    default:
        qDebug() << "unknown type: " << typeStr;
        break;
    }
};

// КОНТРОЛЛЕРЫ
void CallController::handleJoined(const QJsonObject &message) {
    if (connState != Connecting || intentionalLeave)
        return;
    id = message.value("peer_id").toString();
    setRoomJoined(true);
    setState(JoinedRoom);
    QJsonArray peers = message.value("peers").toArray();
    if (!peers.isEmpty()) {
        for (const QJsonValue &value : peers) {
            if (!value.isObject()) {
                continue;
            }
            QJsonObject peer = value.toObject();
            QString peerId = peer.value("peer_id").toString();
            QString peerName = peer.value("name").toString();
            if (!peerId.isEmpty() && peerId != id) {
                peerModel->addPeer(peerId, peerName);
                createPeerForParticipant(peerId, true);
            }
        }
    }
};

void CallController::handlePeerJoined(const QString &peerId, const QString &name, const QJsonObject &message) {
    if (!roomJoined || peerId.isEmpty() || peerId == id)
        return;
    peerModel->addPeer(peerId, name);
    createPeerForParticipant(peerId, false);
    emit peerJoined(peerId, name);
};

void CallController::handlePeerLeft(const QString &peerId, const QJsonObject &message) {
    if (!roomJoined || !peerStates.contains(peerId))
        return;
    peerManager->removePeer(peerId);
    peerStates.remove(peerId);
    reportedPeerErrors.remove(peerId);
    peerModel->removePeer(peerId);
    updatePeerConnectionState();
    emit peerLeft(peerId);
};

void CallController::handleStateChanged(const QString &peerId, const QJsonObject &message) {
    if (!roomJoined || !peerStates.contains(peerId))
        return;
    QString media = message.value("media").toString();
    bool isEnabled = message.value("enabled").toBool();

    if (media == "video") {
        peerModel->setPeerCamera(peerId, isEnabled);
        emit peerCameraChanged(peerId, isEnabled);
    }
    if (media == "audio") {
        peerModel->setPeerMic(peerId, isEnabled);
    }
};

void CallController::handleOffer(const QString &peerId, const QJsonObject &message) {
    const QString sdp = message.value("payload").toObject().value("sdp").toString();
    if (peerId.isEmpty() || sdp.isEmpty()) {
        qWarning() << "Received invalid offer";
        return;
    }

    if (!roomJoined || peerId == id || !createPeerForParticipant(peerId, false)) {
        qWarning() << "Cannot accept offer";
        return;
    }
    peerManager->handleOffer(peerId, sdp);
};

void CallController::handleAnswer(const QString &peerId, const QJsonObject &message) {
    const QString sdp = message.value("payload").toObject().value("sdp").toString();

    if (peerId.isEmpty() || sdp.isEmpty()) {
        qWarning() << "Received invalid answer";
        return;
    }

    if (!roomJoined || !peerStates.contains(peerId)) {
        qWarning() << "Received answer from unknown peer:" << peerId;
        return;
    }
    peerManager->handleAnswer(peerId, sdp);
};

void CallController::handleIce(const QString &peerId, const QJsonObject &message) {
    const QJsonObject payload = message.value("payload").toObject();
    const QString candidate = payload.value("candidate").toString();
    const QString sdpMid = payload.value("sdp_mid").toString();

    if (peerId.isEmpty() || candidate.isEmpty()) {
        qWarning() << "Received invalid ICE candidate";
        return;
    }

    if (!roomJoined || !peerStates.contains(peerId)) {
        qWarning() << "Failed to create peer for ICE:" << peerId;
        return;
    }
    peerManager->handleIce(peerId, candidate, sdpMid);
};

void CallController::handleServerError(const QJsonObject &message) {
    setRoomJoined(false);
    clearPeerConnections();
    setState(Error);
    const QString code = message.value("code").toString();
    const QString detail = message.value("message").toString();
    qWarning() << "Signaling server error:" << code << detail;

    QString messageText = tr("Внутренняя ошибка сервера.");
    if (code == "room-full") {
        messageText = tr("Встреча переполнена.");
    } else if (code == "peer-already-in-room") {
        messageText = tr("Вы уже участвуете в этой встрече.");
    } else if (code == "peer-not-found") {
        messageText = tr("Не удалось установить соединение с участником.");
    } else if (code == "room-not-found" || (code == "internal-error" && detail == "room not found")) {
        messageText = tr("Встреча не найдена.");
    }
    emit errorOccurred(code, messageText);
}

void CallController::handleError(const QString &errorStr) {
    if (intentionalLeave || connState == Error)
        return;
    setRoomJoined(false);
    clearPeerConnections();
    setState(Error);
    emit errorOccurred("socket_error", errorStr);
};

// ЖИЗНЬ ЗВОНКА
void CallController::sendPeerMessage(const QString &to, const QJsonObject &message) {
    QJsonObject outgoing = message;

    if (!roomJoined || !peerStates.contains(to))
        return;
    outgoing["target_id"] = to;
    sigClient->sendJson(outgoing);
};

bool CallController::createPeerForParticipant(const QString &peerId, bool initiateOffer) {
    if (peerId.isEmpty() || peerId == id) {
        return false;
    }

    if (peerStates.contains(peerId)) {
        return peerStates.value(peerId) != "failed";
    }

    auto connection = peerManager->createPeer(peerId);
    if (!connection) {
        peerStates[peerId] = "failed";
        updatePeerConnectionState();
        return false;
    }

    peerStates[peerId] = "new";
    updatePeerConnectionState();
    chatController->preparePeer(peerId, connection, initiateOffer);
    if (initiateOffer) {
        peerManager->createOffer(peerId);
    }
    return true;
};

void CallController::handlePeerStateChanged(const QString &peerId, const QString &state) {
    if (!roomJoined || !peerStates.contains(peerId))
        return;
    peerStates[peerId] = state;
    updatePeerConnectionState();
    if (state == "failed")
        reportPeerError(peerId, "turn_connection_error",
                        tr("Не удалось установить соединение с участником. Попробуйте подключиться повторно."));
    if (state == "connected") {
        reportedPeerErrors.remove(peerId);
        sendMediaState(QStringLiteral("audio"), micEnabled);
        sendMediaState(QStringLiteral("video"), cameraEnabled);
    }
    qDebug() << "Peer state changed:" << peerId << state;
};

void CallController::handlePeerConnectionFailed(const QString &peerId, PeerManager::Failure failure) {
    if (peerStates.contains(peerId))
        peerStates[peerId] = "failed";
    updatePeerConnectionState();
    const QString message = failure == PeerManager::Failure::MediaPreparation
                                ? tr("Не удалось настроить звук и видео.")
                                : tr("Не удалось установить соединение с участником.");
    reportPeerError(peerId, "peer_error", message);
};

void CallController::reportPeerError(const QString &peerId, const QString &code, const QString &message) {
    if (reportedPeerErrors.contains(peerId))
        return;
    reportedPeerErrors.insert(peerId);
    emit errorOccurred(code, message);
}

void CallController::handleLocalIceCandidateReady(const QString &peerId, const QString &candidate,
                                                  const QString &sdpMid) {
    QJsonObject message;
    message["type"] = "ice";
    message["payload"] = QJsonObject{{"candidate", candidate}, {"sdp_mid", sdpMid}};
    sendPeerMessage(peerId, message);
};

void CallController::handleLocalDescriptionReady(const QString &peerId, const QString &type, const QString &sdp) {
    QJsonObject message;
    message["type"] = type;
    message["payload"] = QJsonObject{{"sdp", sdp}};
    sendPeerMessage(peerId, message);
}

void CallController::handleSocketDisconnected() {
    setRoomJoined(false);
    clearPeerConnections();
    if (intentionalLeave) {
        intentionalLeave = false;
        setState(Idle);
        if (!pendingJoinRoomId.isEmpty()) {
            QTimer::singleShot(0, this, [this] {
                if (pendingJoinRoomId.isEmpty())
                    return;
                const auto room = std::exchange(pendingJoinRoomId, QString{});
                joinRoom(room);
            });
        }
        return;
    }
    if (connState != Error) {
        setState(Disconnected);
    }
}

void CallController::clearPeerConnections() {
    const auto peerIds = peerStates.keys();
    chatController->clear();
    peerManager->closeAll();
    for (const QString &peerId : peerIds) {
        peerModel->removePeer(peerId);
    }
    peerStates.clear();
    reportedPeerErrors.clear();
};

void CallController::updatePeerConnectionState() {
    if (!roomJoined || connState == Error)
        return;
    if (peerStates.isEmpty()) {
        setState(JoinedRoom);
        return;
    }
    bool allConnected = true;
    for (const auto &state : peerStates) {
        if (state == "failed" || state == "disconnected" || state == "closed") {
            setState(Disconnected);
            return;
        }
        if (state != "connected")
            allConnected = false;
    }
    setState(allConnected ? Connected : Negotiating);
}

void CallController::createRoom() {
    if (!authClient || !authClient->authenticated() || createRoomReply || intentionalLeave ||
        (connState != Idle && connState != Disconnected && connState != Error))
        return;

    QNetworkRequest request(roomUrl);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + authClient->sessionToken().toUtf8());
    request.setTransferTimeout(10000);
    auto *reply = networkManager->post(request, QByteArray{});
    createRoomReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        if (createRoomReply != reply) {
            reply->deleteLater();
            return;
        }
        createRoomReply.clear();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool success = reply->error() == QNetworkReply::NoError && status >= 200 && status < 300;
        const auto document = QJsonDocument::fromJson(reply->readAll());
        reply->deleteLater();
        if (!success) {
            qWarning() << "Room creation failed:" << status << reply->error() << reply->errorString();
            if (status == 401) {
                emit errorOccurred("create_room_error", tr("Срок действия сессии истёк. Войдите снова."));
            } else if (status == 0) {
                emit errorOccurred("create_room_error", tr("Не удалось подключиться к серверу."));
            } else {
                emit errorOccurred("create_room_error", tr("Не удалось создать встречу."));
            }
            return;
        }
        const auto room = document.object().value("room_id").toString().trimmed();
        if (!document.isObject() || room.isEmpty()) {
            qWarning() << "The server returned an invalid room ID";
            emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
            return;
        }
        joinRoom(room);
    });
}

void CallController::joinRoom(const QString &roomId) {
    const QString room = roomId.trimmed();
    if (room.isEmpty())
        return;
    if (intentionalLeave) {
        pendingJoinRoomId = room;
        return;
    }
    if (createRoomReply || turnReply || (connState != Idle && connState != Disconnected && connState != Error))
        return;
    if (!authClient || !authClient->authenticated()) {
        emit errorOccurred("turn_session_error", tr("Войдите в аккаунт, чтобы присоединиться к встрече."));
        return;
    }
    if (sigClient->isActive()) {
        leaveCall();
        if (intentionalLeave) {
            pendingJoinRoomId = room;
            return;
        }
    }
    intentionalLeave = false;
    setRoomJoined(false);
    clearPeerConnections();
    id.clear();
    currentRoomId = room;

    QNetworkRequest request(authClient->apiUrl(QStringLiteral("/creds")));
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + authClient->sessionToken().toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(10000);
    auto *reply = networkManager->post(request, QByteArray{});
    turnReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, room] {
        reply->deleteLater();
        if (turnReply != reply)
            return;
        turnReply.clear();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status != 200 ||
            !configureTurn(QJsonDocument::fromJson(reply->readAll()).object())) {
            if (reply->error() != QNetworkReply::NoError || status != 200) {
                qWarning() << "TURN credentials request failed:" << status << reply->error() << reply->errorString();
            } else {
                qWarning() << "The server returned invalid TURN credentials";
            }
            setState(Error);
            if (status == 401) {
                emit errorOccurred("turn_session_error", tr("Срок действия сессии истёк. Войдите снова."));
            } else if (status == 0) {
                emit errorOccurred("turn_credentials_error", tr("Не удалось подключиться к серверу."));
            } else {
                emit errorOccurred("turn_credentials_error",
                                   tr("Не удалось подключиться к встрече. Попробуйте ещё раз."));
            }
            return;
        }

        if (!authClient || !authClient->authenticated()) {
            setState(Error);
            emit errorOccurred("turn_session_error", tr("Войдите в аккаунт, чтобы присоединиться к встрече."));
            return;
        }
        QUrl url(signalingUrl);
        QUrlQuery query;
        query.addQueryItem("room_id", room);
        url.setQuery(query);
        sigClient->connectToServer(url, authClient->sessionToken());
    });
    setState(Connecting);
}

bool CallController::copyRoomCode() const {
    if (!roomJoined || currentRoomId.isEmpty())
        return false;

    QGuiApplication::clipboard()->setText(currentRoomId);
    return true;
}

bool CallController::configureTurn(const QJsonObject &credentials) {
    const auto username = credentials.value("username").toString();
    const auto password = credentials.value("credential").toString();
    const auto expiresAt = QDateTime::fromString(credentials.value("expires_at").toString(), Qt::ISODate);
    const auto uri = credentials.value("url").toString().trimmed();
    if (username.trimmed().isEmpty() || password.trimmed().isEmpty() || !expiresAt.isValid() ||
        expiresAt <= QDateTime::currentDateTimeUtc() || !uri.startsWith("turn:", Qt::CaseInsensitive))
        return false;

    const auto endpoint = uri.mid(5);
    const QUrl url(endpoint.startsWith("//") ? uri : QStringLiteral("turn://") + endpoint, QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty() || url.authority().contains('@') || !url.path().isEmpty() ||
        url.hasFragment() || (url.hasQuery() && url.query() != QStringLiteral("transport=udp")) || url.port() == 0)
        return false;

    rtc::Configuration ice;
    ice.iceTransportPolicy = rtc::TransportPolicy::Relay;
    ice.iceServers.emplace_back(url.host(QUrl::EncodeUnicode).toStdString(), static_cast<uint16_t>(url.port(3478)),
                                username.toStdString(), password.toStdString());
    return peerManager->setConfiguration(ice);
}

void CallController::setRoomJoined(bool joined) {
    if (roomJoined == joined)
        return;
    roomJoined = joined;
    emit roomJoinedChanged(joined);
    if (!joined) {
        if (micEnabled)
            micToggleConfirmed(false);
        if (cameraEnabled)
            cameraToggleConfirmed(false);
    }
}

void CallController::leaveCall() {
    pendingJoinRoomId.clear();
    createRoomReply.clear();
    if (auto *reply = turnReply.data()) {
        turnReply.clear();
        reply->abort();
    }
    intentionalLeave = intentionalLeave || sigClient->isActive();
    setRoomJoined(false);
    clearPeerConnections();
    sigClient->disconnectFromServer();
    setState(Idle);
};

CallController::ConnState CallController::getState() const {
    return connState;
};

void CallController::setState(ConnState state) {
    if (this->connState != state) {
        this->connState = state;
        emit stateChanged();
    }
};

// ВЗАИМОДЕЙСТВИЕ С МЕДИА
bool CallController::isMicEnabled() const {
    return micEnabled;
};
bool CallController::isCameraEnabled() const {
    return cameraEnabled;
};

void CallController::toggleMic() {
    emit micToggleRequested(!micEnabled);
};

void CallController::toggleCamera() {
    emit cameraToggleRequested(!cameraEnabled);
};

void CallController::micToggleConfirmed(bool enable) {
    micEnabled = enable;
    if (!enable)
        setSpeaking(false);
    emit micEnabledChanged(micEnabled);
    sendMediaState(QStringLiteral("audio"), enable);
};

void CallController::setSpeaking(bool active) {
    active = active && micEnabled;
    if (speaking == active)
        return;
    speaking = active;
    emit speakingChanged();
}

void CallController::cameraToggleConfirmed(bool enable) {
    cameraEnabled = enable;
    emit cameraEnabledChanged(cameraEnabled);
    sendMediaState(QStringLiteral("video"), enable);
};

void CallController::sendMediaState(const QString &media, bool enabled) {
    if (roomJoined) {
        sigClient->sendJson({{"type", typeMap.key(MessageType::StateChanged)},
                             {"peer_id", id},
                             {"media", media},
                             {"enabled", enabled}});
    }
}

void CallController::mediaError(const QString code, const QString msg) {
    emit errorOccurred(code, msg);
};
