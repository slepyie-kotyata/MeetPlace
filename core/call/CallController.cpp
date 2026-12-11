#include "CallController.h"
#include "call/PeerManager.h"
#include "models/PeerModel.h"
#include "net/SignalClient.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>
#include <qlogging.h>
#include <qobject.h>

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

CallController::CallController(QObject *parent)
    : QObject(parent), connState(Idle), micEnabled(false), cameraEnabled(false) {
    peerModel = new PeerModel(this);
    sigClient = new SignalClient(this);
    peerManager = new PeerManager(this);

    connect(sigClient, &SignalClient::socketDisconnected, this, &CallController::handleSocketDisconnected);
    connect(sigClient, &SignalClient::socketError, this, &CallController::handleError);
    connect(sigClient, &SignalClient::messageReceived, this, &CallController::handleMessage);
    connect(peerManager, &PeerManager::localDescriptionReady, this, &CallController::handleLocalDescriptionReady);
    connect(peerManager, &PeerManager::localIceCandidateReady, this, &CallController::handleLocalIceCandidateReady);
    connect(peerManager, &PeerManager::peerStateChanged, this, &CallController::handlePeerStateChanged);
    connect(peerManager, &PeerManager::peerError, this, &CallController::handlePeerError);
};

void CallController::handleMessage(const QJsonObject &message) {
    QString typeStr = message.value("type").toString();
    QString id = message.value("peerId").toString();
    QString name = message.value("name").toString();
    QJsonDocument doc(message);
    QString jsonString = doc.toJson(QJsonDocument::Indented);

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
        handleStateChanged(id, name, message);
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
    qDebug() << "message: " << jsonString;
};

// КОНТРОЛЛЕРЫ
void CallController::handleJoined(const QJsonObject &message) {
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
            createPeerForParticipant(peerId, true);
            peerModel->addPeer(peerId, peerName);
        }
    }
};

void CallController::handlePeerJoined(const QString &peerId, const QString &name, const QJsonObject &message) {
    peerModel->addPeer(peerId, name);
    createPeerForParticipant(peerId, false);
    emit peerJoined(peerId, name);
};

void CallController::handlePeerLeft(const QString &peerId, const QJsonObject &message) {
    peerManager->removePeer(peerId);
    peerStates.remove(peerId);
    peerModel->removePeer(peerId);
    emit peerLeft(peerId);
};

void CallController::handleStateChanged(const QString &peerId, const QString &name, const QJsonObject &message) {
    QString media = message.value("media").toString();
    bool isEnabled = message.value("enabled").toBool();

    if (media == "video") {
        peerModel->setPeerCamera(id, isEnabled);
    }
    if (media == "audio") {
        peerModel->setPeerMic(id, isEnabled);
    }
};

void CallController::handleOffer(const QString &peerId, const QJsonObject &message) {
    const QString sdp = message.value("sdp").toString();
    if (peerId.isEmpty() || sdp.isEmpty()) {
        qWarning() << "Received invalid offer";
        return;
    }

    if (!createPeerForParticipant(peerId, false)) {
        qWarning() << "Failed to create peer for offer:" << peerId;
        return;
    }
    peerManager->handleOffer(peerId, sdp);
};

void CallController::handleAnswer(const QString &peerId, const QJsonObject &message) {
    const QString sdp = message.value("sdp").toString();

    if (peerId.isEmpty() || sdp.isEmpty()) {
        qWarning() << "Received invalid answer";
        return;
    }

    if (!peerStates.contains(peerId)) {
        qWarning() << "Received answer from unknown peer:" << peerId;
        return;
    }
    peerManager->handleAnswer(peerId, sdp);
};

void CallController::handleIce(const QString &peerId, const QJsonObject &message) {
    const QString candidate = message.value("candidate").toString();
    const QString sdpMid = message.value("sdp_mid").toString();

    if (peerId.isEmpty() || candidate.isEmpty()) {
        qWarning() << "Received invalid ICE candidate";
        return;
    }

    if (!createPeerForParticipant(peerId, false)) {
        qWarning() << "Failed to create peer for ICE:" << peerId;
        return;
    }
    peerManager->handleIce(peerId, candidate, sdpMid);
};

void CallController::handleServerError(const QJsonObject &message) {
    setState(Error);
    QString code = message.value("code").toString();
    QString msg = message.value("message").toString();
    emit errorOccurred(code, msg);
}

void CallController::handleError(const QString &errorStr) {
    emit errorOccurred("socket_error", errorStr);
    setState(Error);
};

// ЖИЗНЬ ЗВОНКА
void CallController::sendPeerMessage(const QString &to, const QJsonObject &message) {
    // if (!roomJoined) {
    //     return;
    // }
    QJsonObject outgoing = message;

    outgoing["peer_id"] = id;
    outgoing["to"] = to;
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
        return false;
    }

    peerStates[peerId] = "new";
    if (initiateOffer) {
        peerManager->createOffer(peerId);
    }
    return true;
};

void CallController::handlePeerStateChanged(const QString &peerId, const QString &state) {
    peerStates[peerId] = state;
    qDebug() << "Peer state changed:" << peerId << state;
};

void CallController::handlePeerError(const QString &peerId, const QString &message) {
    peerStates[peerId] = "failed";
    emit errorOccurred("peer_error", QString("Peer %1: %2").arg(peerId, message));
};

void CallController::handleLocalIceCandidateReady(const QString &peerId, const QString &candidate,
                                                  const QString &sdpMid) {
    // if (!roomJoined) { return; }
    QJsonObject message;
    message["type"] = "ice";
    message["candidate"] = candidate;
    message["sdp_mid"] = sdpMid;
    sendPeerMessage(peerId, message);
};

void CallController::handleLocalDescriptionReady(const QString &peerId, const QString &type, const QString &sdp) {
    // if (!roomJoined) { return; }
    QJsonObject message;
    message["type"] = type;
    message["sdp"] = sdp;
    sendPeerMessage(peerId, message);
}

void CallController::handleSocketDisconnected() {
    clearPeerConnections();
    // if (intentionalLeave) {
    //     intentionalLeave = false;
    //     return;
    // }
    if (connState != Error) {
        setState(Disconnected);
    }
}

void CallController::clearPeerConnections() {
    const auto peerIds = peerStates.keys();
    peerManager->closeAll();
    for (const QString &peerId : peerIds) {
        peerModel->removePeer(peerId);
    }
    peerStates.clear();
};

void CallController::joinCall(const QString &roomId, const QString &peerId) {
    setState(Connecting);
    id = peerId;

    QUrl url(WS_URL);
    QUrlQuery query;
    query.addQueryItem("room_id", roomId);
    query.addQueryItem("peer_id", id);
    url.setQuery(query);

    sigClient->connectToServer(url);
};

void CallController::leaveCall() {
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
    emit micEnabledChanged(micEnabled);

    QJsonObject msg;
    msg["type"] = typeMap.key(MessageType::StateChanged);
    msg["peerId"] = id;
    msg["media"] = "audio";
    msg["enabled"] = micEnabled;
    sigClient->sendJson(msg);
};

void CallController::cameraToggleConfirmed(bool enable) {
    cameraEnabled = enable;
    emit cameraEnabledChanged(cameraEnabled);

    QJsonObject msg;
    msg["type"] = typeMap.key(MessageType::StateChanged);
    msg["peerId"] = id;
    msg["media"] = "video";
    msg["enabled"] = cameraEnabled;
    sigClient->sendJson(msg);
};

void CallController::mediaError(const QString code, const QString msg) {
    emit errorOccurred(code, msg);
};