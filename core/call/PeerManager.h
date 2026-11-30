#ifndef PEERMANAGER_H
#define PEERMANAGER_H

#include "rtc/peerconnection.hpp"
#include "rtc/configuration.hpp"
#include <QObject>
#include <QList>
#include <QString>
#include <QHash>
#include <qobject.h>
#include <qtmetamacros.h>

struct PendingIceCandidate {
    QString candidate; // сам ICE кандидат
    QString sdpMid; // строковый идентификатор медиасекции
};

struct PeerContext {
    std::shared_ptr<rtc::PeerConnection> connection; // WebRTC соединение
    bool remoteDescriptionSet = false; // условие установки соединения (получения offer или answer)
    QList<PendingIceCandidate> pendingIceCandidates; // очередь кандидатов
};

class PeerManager : public QObject {
    Q_OBJECT
signals:
   void localDescriptionReady(const QString &peerId, const QString &type, const QString &sdp);
   void localIceCandidateReady( const QString &peerId, const QString &candidate, const QString &sdpMid, int sdpMLineIndex);
   void connectionStateChanged(const QString &peerId, const QString &state);
   void peerError(const QString &peerId, const QString &message);
public:
    PeerManager(QObject *parent = nullptr);
    // операции с Peer-соединением
    void createPeer(const QString &peerId);
    void removePeer(const QString &peerId);
    void closeAll();
    // работа с SDP
    void createOffer(const QString &peerId);
    void handleOffer(const QString &peerId, const QString &sdp);
    void handleAnswer(const QString &peerId,const QString &sdp);
    void handleIce(const QString &peerId, const QString &candidate, const QString &sdpMid);
private:
    QHash<QString, PeerContext> m_peers;
    rtc::Configuration m_config;
    void flushPendingIce(const QString &peerId); // очистка от ненужных кандидатов
    bool hasPeer(const QString &peerId) const;
    bool isConnected(const QString &peerId) const;
};
#endif
