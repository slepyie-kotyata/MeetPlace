#include "call/PeerManager.h"
#include "rtc/peerconnection.hpp"
#include <QDebug>
#include <QTimer>
#include <memory>
#include <qobject.h>
#include <stdexcept>

PeerManager::PeerManager(QObject *parent) : QObject(parent) {
    config.iceServers.emplace_back("stun:stun.l.google.com:19302");
    config.disableAutoNegotiation = true;
};

PeerManager::~PeerManager() {
    closeAll();
};

void PeerManager::reportFailure(const QString &peerId, const QString &detail, Failure failure) {
    emit peerError(peerId, detail);
    emit peerConnectionFailed(peerId, failure);
}

bool PeerManager::setConfiguration(const rtc::Configuration &configuration) {
    if (!peers.isEmpty())
        return false;
    if (configuration.iceTransportPolicy == rtc::TransportPolicy::Relay) {
        bool hasTurn = false;
        for (const auto &server : configuration.iceServers)
            hasTurn |= server.type == rtc::IceServer::Type::Turn;
        if (!hasTurn)
            return false;
    }
    config = configuration;
    config.disableAutoNegotiation = true;
    return true;
}

void PeerManager::setPrepareMedia(PrepareMedia prepare) {
    prepareMedia = std::move(prepare);
}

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

PeerContext *PeerManager::findPeerContext(const QString &peerId) {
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

// обработка событий САМОГО WebRTC подключения (API библиотеки libdatachannel)
//  по факту мы просто перекидываем все в CallController
void PeerManager::setupCallbacks(const QString &peerId, const std::shared_ptr<rtc::PeerConnection> &connection) {
    std::weak_ptr<rtc::PeerConnection> weakConnection = connection;
    connection->onLocalDescription([this, peerId, weakConnection](rtc::Description description) {
        QMetaObject::invokeMethod(
            this,
            [this, peerId, description, weakConnection]() {
                if (!isCurrentPeer(peerId, weakConnection)) {
                    return;
                }
                emit localDescriptionReady(peerId, QString::fromStdString(description.typeString()),
                                           QString::fromStdString(std::string(description)));
            },
            Qt::QueuedConnection);
    });
    connection->onLocalCandidate([this, peerId, weakConnection](rtc::Candidate candidate) {
        QMetaObject::invokeMethod(
            this,
            [this, peerId, candidate, weakConnection]() {
                if (!isCurrentPeer(peerId, weakConnection)) {
                    return;
                }
                emit localIceCandidateReady(peerId, QString::fromStdString(candidate.candidate()),
                                            QString::fromStdString(candidate.mid()));
            },
            Qt::QueuedConnection);
    });
    connection->onStateChange([this, peerId, weakConnection](rtc::PeerConnection::State state) {
        const QString stateStr = stateToString(state);
        QMetaObject::invokeMethod(
            this,
            [this, peerId, weakConnection, stateStr]() {
                if (!isCurrentPeer(peerId, weakConnection)) {
                    return;
                }

                if (stateStr == QStringLiteral("connected")) {
                    rtc::Candidate local, remote;
                    if (const auto peer = weakConnection.lock();
                        peer && peer->getSelectedCandidatePair(&local, &remote)) {
                        using Type = rtc::Candidate::Type;
                        const auto kind = [](Type type) {
                            switch (type) {
                            case Type::Host:
                                return "host";
                            case Type::ServerReflexive:
                                return "srflx";
                            case Type::PeerReflexive:
                                return "prflx";
                            case Type::Relayed:
                                return "relay";
                            default:
                                return "unknown";
                            }
                        };
                        qInfo() << "Selected ICE candidate types:" << kind(local.type()) << kind(remote.type());
                    }
                }
                emit peerStateChanged(peerId, stateStr);
            },
            Qt::QueuedConnection);
    });
    connection->onTrack([this, peerId, weakConnection](std::shared_ptr<rtc::Track> track) {
        QMetaObject::invokeMethod(
            this,
            [this, peerId, weakConnection, track]() {
                if (isCurrentPeer(peerId, weakConnection))
                    emit remoteTrackReady(peerId, track);
            },
            Qt::QueuedConnection);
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
        std::weak_ptr<rtc::PeerConnection> weakConnection = connection;
        QTimer::singleShot(30000, this, [this, peerId, weakConnection]() {
            if (!isCurrentPeer(peerId, weakConnection))
                return;
            const auto connection = weakConnection.lock();
            if (connection && connection->state() != rtc::PeerConnection::State::Connected)
                reportFailure(peerId, QStringLiteral("Peer connection timed out"));
        });
    } catch (const std::exception &e) {
        qWarning() << "Failed to create peer:" << peerId << e.what();
        if (connection) {
            connection->close();
        }

        reportFailure(peerId, QStringLiteral("Failed to create peer"));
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
    emit peerClosing(peerId);
    it->pendingIceCandidates.clear();
    peers.remove(peerId);

    if (connection) {
        connection->onLocalDescription(nullptr);
        connection->onLocalCandidate(nullptr);
        connection->onStateChange(nullptr);
        connection->onTrack(nullptr);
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
        if (prepareMedia && !prepareMedia(peerId, it->connection, true)) {
            reportFailure(peerId, QStringLiteral("Media preparation failed"), Failure::MediaPreparation);
            return;
        }
        it->connection->setLocalDescription(rtc::Description::Type::Offer);
    } catch (const std::exception &e) {
        qWarning() << "Failed to create offer for peer" << peerId << e.what();
        reportFailure(peerId, QStringLiteral("Failed to create offer"));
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
        connection->setRemoteDescription(rtc::Description(sdp.toStdString(), rtc::Description::Type::Offer));
        if (!connection->remoteDescription()) {
            throw std::runtime_error("Remote description was not applied");
        }

        it->remoteDescriptionSet = true;
        flushPendingIce(peerId);
        if (!isCurrentPeer(peerId, connection)) {
            return;
        }
        if (prepareMedia && !prepareMedia(peerId, connection, false)) {
            reportFailure(peerId, QStringLiteral("Media preparation failed"), Failure::MediaPreparation);
            return;
        }
        connection->setLocalDescription(rtc::Description::Type::Answer);
    } catch (const std::exception &e) {
        qWarning() << "Failed to handle offer from peer" << peerId << e.what();
        reportFailure(peerId, QStringLiteral("Failed to handle offer"));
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
        connection->setRemoteDescription(rtc::Description(sdp.toStdString(), rtc::Description::Type::Answer));
        if (!connection->remoteDescription()) {
            throw std::runtime_error("Remote description was not applied");
        }

        it->remoteDescriptionSet = true;
        flushPendingIce(peerId);
    } catch (const std::exception &e) {
        qWarning() << "Failed to handle answer from peer" << peerId << e.what();
        reportFailure(peerId, QStringLiteral("Failed to handle answer"));
    }
};

void PeerManager::handleIce(const QString &peerId, const QString &candidate, const QString &sdpMid) {
    auto *it = findPeerContext(peerId);
    if (!it || !it->connection) {
        emit peerError(peerId, QStringLiteral("Peer does not exist"));
        return;
    }

    if (!it->remoteDescriptionSet) {
        if (it->pendingIceCandidates.size() >= MaxPendingIceCandidates) {
            emit peerError(peerId, QStringLiteral("Pending ICE candidate limit exceeded"));
            return;
        }
        PendingIceCandidate ice{candidate, sdpMid};
        it->pendingIceCandidates.append(ice);
        return;
    }

    try {
        it->connection->addRemoteCandidate(rtc::Candidate(candidate.toStdString(), sdpMid.toStdString()));
    } catch (const std::exception &e) {
        qWarning() << "Failed to add remote ICE candidate for peer" << peerId << e.what();
        emit peerError(peerId, QStringLiteral("Failed to add remote ICE candidate"));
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
            connection->addRemoteCandidate(rtc::Candidate(ice.candidate.toStdString(), ice.sdpMid.toStdString()));
        } catch (const std::exception &e) {
            qWarning() << "Failed to add queued ICE candidate for peer" << peerId << e.what();
            errors.append(QStringLiteral("Failed to add queued ICE candidate"));
        }
    }
    for (const QString &error : errors) {
        emit peerError(peerId, error);
    }
};
