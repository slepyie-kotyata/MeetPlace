#include "call/PeerManager.h"
#include "rtc/peerconnection.hpp"
#include <memory>
#include <qobject.h>
#include <stdexcept>

PeerManager::PeerManager(QObject *parent) : QObject(parent) {
    config.iceServers.emplace_back(
        "stun:stun.l.google.com:19302"
    );
    config.disableAutoNegotiation = true;
};

PeerManager::~PeerManager() {
    closeAll();
};

void PeerManager::closeAll() {
    const auto peerIds = peers.keys();
    for (const QString &peerId : peerIds) {
        removePeer(peerId);
    }
};

QString PeerManager::stateToString(rtc::PeerConnection::State state) {
    switch (state) {
        case rtc::PeerConnection::State::New:
            return QStringLiteral("new");
        case rtc::PeerConnection::State::Connecting:
            return QStringLiteral("connecting");
        case rtc::PeerConnection::State::Connected:
            return QStringLiteral("connected");
        case rtc::PeerConnection::State::Disconnected:
            return QStringLiteral("disconnected");
        case rtc::PeerConnection::State::Failed:
            return QStringLiteral("failed");
        case rtc::PeerConnection::State::Closed:
            return QStringLiteral("closed");
    }
    return QStringLiteral("unknown");
};

// bool PeerManager::isConnected(const QString &peerId) const
// {
//     auto it = peers.find(peerId);
//     if (it == peers.end() || !it->connection) {
//         return false;
//     }  
//     return it->connection->state() == rtc::PeerConnection::State::Connected;
// };

PeerContext* PeerManager::findPeerContext(const QString &peerId) {
    auto it = peers.find(peerId);
    if (it == peers.end()) {
        return nullptr;   
    }
    return &it.value();
}

bool PeerManager::isCurrentPeer(const QString &peerId, const std::weak_ptr<rtc::PeerConnection> &connection) const {
    auto source = connection.lock();
    auto it = peers.constFind(peerId);
    return source && it != peers.cend() && it->connection == source;
}

//обработка событий САМОГО WebRTC подключения (API библиотеки libdatachannel)
// по факту мы просто перекидываем все в CallController
void PeerManager::setupCallbacks(const QString &peerId, const std::shared_ptr<rtc::PeerConnection> &connection) {
    std::weak_ptr<rtc::PeerConnection> weakConnection = connection;
    connection->onLocalDescription([this, peerId, weakConnection](rtc::Description description){
        QMetaObject::invokeMethod(this, [this, peerId, description, weakConnection]() {
                if (!isCurrentPeer(peerId, weakConnection)) { return; }
                emit localDescriptionReady(
                    peerId, 
                    QString::fromStdString(description.typeString()), 
                    QString::fromStdString(std::string(description))
                );
            },
            Qt::QueuedConnection
        );
    });
    connection->onLocalCandidate([this, peerId, weakConnection](rtc::Candidate candidate) {
        QMetaObject::invokeMethod(this, [this, peerId, candidate, weakConnection]() {
                if (!isCurrentPeer(peerId, weakConnection)) { return; }
                emit localIceCandidateReady(
                    peerId, 
                    QString::fromStdString(candidate.candidate()), 
                    QString::fromStdString(candidate.mid())
                );
            },
            Qt::QueuedConnection
        );
    });
    connection->onStateChange([this, peerId, weakConnection](rtc::PeerConnection::State state) {
        const QString stateStr = stateToString(state);
        QMetaObject::invokeMethod(this, [this, peerId, weakConnection, stateStr]() {
                if (!isCurrentPeer(peerId, weakConnection)) { return; }
                emit peerStateChanged(peerId, stateStr);
            },
            Qt::QueuedConnection
        );
    });
};

std::shared_ptr<rtc::PeerConnection> PeerManager::createPeer(const QString &peerId) {
    if (peers.contains(peerId)) {
        return peers[peerId].connection;
    }
    std::shared_ptr<rtc::PeerConnection> connection;

    try {
        connection = std::make_shared<rtc::PeerConnection>(config);
        setupCallbacks(peerId, connection);

        PeerContext context;
        context.connection = connection;

        peers.insert(peerId, context);
    } catch (const std::exception &e) {
        if (connection) {
            connection->close();
        }

        emit peerError(
            peerId,
            QStringLiteral("Failed to create peer: %1")
                .arg(QString::fromStdString(e.what()))
        );
        return nullptr;
    }
    return connection;
};

void PeerManager::removePeer(const QString &peerId) {
    auto *it = findPeerContext(peerId);
    if (!it) {
        return;
    }

    auto connection = it->connection;
    it->pendingIceCandidates.clear();
    peers.remove(peerId);

    if (connection) {
        connection->close();
    }
};

void PeerManager::createOffer(const QString &peerId) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection) {
        emit peerError(peerId, "Peer does not exist");
        return;
    }

    try {
        it->connection->setLocalDescription(rtc::Description::Type::Offer);
    } catch (const std::exception &e) {
        emit peerError(
            peerId,
            QStringLiteral("Failed to create offer: %1")
                .arg(QString::fromStdString(e.what()))
        );
    }
};

void PeerManager::handleOffer(const QString &peerId, const QString &sdp) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection) {
        emit peerError(peerId, QStringLiteral("Peer does not exist"));
        return;
    }

    auto connection = it->connection;
    try {
        connection->setRemoteDescription(rtc::Description(sdp.toStdString(),rtc::Description::Type::Offer));
        if (!connection->remoteDescription()) {
            throw std::runtime_error(
                "Remote description was not applied"
            );
        }
        
        it->remoteDescriptionSet = true;
        flushPendingIce(peerId);
        if (!isCurrentPeer(peerId, connection)) {
            return;
        }
        connection->setLocalDescription(rtc::Description::Type::Answer);
    } catch (const std::exception &e) {
        emit peerError(
            peerId,
            QStringLiteral("Failed to handle offer: %1")
                .arg(QString::fromStdString(e.what()))
        );
    }
};

void PeerManager::handleAnswer(const QString &peerId, const QString &sdp) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection) {
        emit peerError(peerId, QStringLiteral("Peer does not exist"));
        return;
    }
    auto connection = it->connection;

    try {
        connection->setRemoteDescription(rtc::Description(sdp.toStdString(),rtc::Description::Type::Answer));
        if (!connection->remoteDescription()) {
            throw std::runtime_error(
                "Remote description was not applied"
            );
        }
        
        it->remoteDescriptionSet = true;
        flushPendingIce(peerId);
    } catch (const std::exception &e) {
        emit peerError(
            peerId,
            QStringLiteral("Failed to handle answer: %1")
                .arg(QString::fromStdString(e.what()))
        );
    }
};

void PeerManager::handleIce(const QString &peerId, const QString &candidate, const QString &sdpMid) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection) {
        emit peerError(peerId, QStringLiteral("Peer does not exist"));
        return;
    }

    if (!it->remoteDescriptionSet) {
        PendingIceCandidate ice {
            candidate,
            sdpMid
        };
        it->pendingIceCandidates.append(ice);
        return;
    }

    try {
        it->connection->addRemoteCandidate(
            rtc::Candidate(
                candidate.toStdString(),
                sdpMid.toStdString()
            )
        );
    } catch (const std::exception &e) {
        emit peerError(
            peerId,
            QStringLiteral("Failed to add remote ICE candidate: %1")
                .arg(QString::fromStdString(e.what()))
        );
    }
};

void PeerManager::flushPendingIce(const QString &peerId) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection || !it->remoteDescriptionSet) {
        return;
    }
    
    auto connection = it->connection;
    QList<QString> errors;

    while (!it->pendingIceCandidates.isEmpty()) {
        const auto ice = it->pendingIceCandidates.takeFirst();
        try {
            connection->addRemoteCandidate(
                rtc::Candidate(
                    ice.candidate.toStdString(),
                    ice.sdpMid.toStdString()
                )
            );
        } catch (const std::exception &e) {
            errors.append(
                QStringLiteral("Failed to add queued ICE candidate: %1")
                    .arg(QString::fromStdString(e.what()))
            );
        }
    }
    for (const QString &error : errors) {
        emit peerError(peerId, error);
    }
};