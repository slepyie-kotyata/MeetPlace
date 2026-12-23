#ifndef PEERMANAGER_H
#define PEERMANAGER_H

#include "rtc/configuration.hpp"
#include "rtc/peerconnection.hpp"
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <functional>
#include <qobject.h>
#include <qtmetamacros.h>

struct PendingIceCandidate {
    QString candidate; // сам ICE кандидат
    QString sdpMid;    // строковый идентификатор медиасекции
};

struct PeerContext {
    std::shared_ptr<rtc::PeerConnection> connection; // WebRTC соединение
    bool remoteDescriptionSet = false;               // условие установки соединения (получения offer или answer)
    QList<PendingIceCandidate> pendingIceCandidates; // очередь кандидатов
};

class PeerManager : public QObject {
    Q_OBJECT
  public:
    enum class Failure { Connection, MediaPreparation };
    Q_ENUM(Failure)

  signals:
    void localDescriptionReady(const QString &peerId, const QString &type, const QString &sdp);          // есть sdp
    void localIceCandidateReady(const QString &peerId, const QString &candidate, const QString &sdpMid); // есть
                                                                                                         // кандидат
    void peerStateChanged(const QString &peerId, const QString &state);
    void peerError(const QString &peerId, const QString &message);
    void peerConnectionFailed(const QString &peerId, Failure failure);
    void remoteTrackReady(const QString &peerId, std::shared_ptr<rtc::Track> track);
    void peerClosing(const QString &peerId);

  public:
    PeerManager(QObject *parent = nullptr);
    ~PeerManager() override;
    // Вызывается в Qt-потоке до offer и после remote offer, но до answer.
    using PrepareMedia = std::function<bool(const QString &, const std::shared_ptr<rtc::PeerConnection> &, bool)>;
    bool setConfiguration(const rtc::Configuration &configuration);
    void setPrepareMedia(PrepareMedia prepare);
    // операции с Peer-соединением
    std::shared_ptr<rtc::PeerConnection> createPeer(const QString &peerId);
    void removePeer(const QString &peerId);
    void closeAll();
    // работа с SDP
    void createOffer(const QString &peerId);
    void handleOffer(const QString &peerId, const QString &sdp);
    void handleAnswer(const QString &peerId, const QString &sdp);
    void handleIce(const QString &peerId, const QString &candidate, const QString &sdpMid);

  private:
    void reportFailure(const QString &peerId, const QString &detail, Failure failure = Failure::Connection);
    void flushPendingIce(const QString &peerId); // очистка от ненужных кандидатов
    PeerContext *findPeerContext(const QString &peerId);
    // bool isConnected(const QString &peerId) const;
    // TODO: метод добавления трека (аудио, видео)
    void setupCallbacks(const QString &peerId, const std::shared_ptr<rtc::PeerConnection> &connection);
    bool isCurrentPeer(const QString &peerId, const std::weak_ptr<rtc::PeerConnection> &connection) const;
    static QString stateToString(rtc::PeerConnection::State state);
    QHash<QString, PeerContext> peers;
    rtc::Configuration config;
    PrepareMedia prepareMedia;
    static constexpr int MaxPendingIceCandidates = 256;
};
#endif
