#ifndef CALLCONTROLLER_H
#define CALLCONTROLLER_H

#include "call/PeerManager.h"
#include "chat/ChatController.h"
#include "models/PeerModel.h"
#include "net/SignalClient.h"
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QUrl>
#include <qobject.h>
#include <qtmetamacros.h>

class AuthClient;
class QNetworkAccessManager;
class QNetworkReply;
class CallController : public QObject {
    Q_OBJECT
  public:
    enum ConnState { Idle, Connecting, JoinedRoom, Negotiating, Connected, Disconnected, Reconnecting, Error };
    Q_ENUM(ConnState)
    Q_PROPERTY(ConnState connState READ getState NOTIFY stateChanged)
    Q_PROPERTY(bool micEnabled READ isMicEnabled NOTIFY micEnabledChanged)
    Q_PROPERTY(bool speaking READ isSpeaking NOTIFY speakingChanged)
    Q_PROPERTY(bool cameraEnabled READ isCameraEnabled NOTIFY cameraEnabledChanged)
    Q_PROPERTY(QString roomId READ roomId NOTIFY stateChanged)
    Q_PROPERTY(bool roomJoined READ isRoomJoined NOTIFY roomJoinedChanged)
    Q_PROPERTY(QAbstractItemModel *participants READ participants CONSTANT)
    Q_PROPERTY(ChatController *chat READ chat CONSTANT)
  signals:
    // для аудио и видео движка
    void micToggleRequested(bool enable);
    void cameraToggleRequested(bool enable);
    // для QML (насчет нас)
    void stateChanged();
    void micEnabledChanged(bool enabled);
    void speakingChanged();
    void cameraEnabledChanged(bool enabled);
    void errorOccurred(const QString &code, const QString &message);
    // возможно перенести
    void peerJoined(const QString &peerId, const QString &name);
    void peerLeft(const QString &peerId);
    void peerCameraChanged(const QString &peerId, bool enabled);
    void roomJoinedChanged(bool joined);

  public:
    CallController(AuthClient *authClient, QObject *parent = nullptr);
    CallController(const QUrl &signalingUrl, AuthClient *authClient, QObject *parent = nullptr,
                   const QUrl &roomUrl = QUrl(QStringLiteral("https://meetplace.enjine.ru/room")));
    ConnState getState() const;
    bool isMicEnabled() const;
    bool isSpeaking() const {
        return speaking;
    }
    void setSpeaking(bool active);
    void setPeerSpeaking(const QString &peerId, bool active) {
        peerModel->setPeerSpeaking(peerId, active);
    }
    bool isCameraEnabled() const;
    bool isRoomJoined() const {
        return roomJoined;
    }
    QString roomId() const {
        return currentRoomId;
    }
    QAbstractItemModel *participants() const {
        return peerModel;
    }
    ChatController *chat() const {
        return chatController;
    }
    Q_INVOKABLE void createRoom();
    Q_INVOKABLE void joinRoom(const QString &roomId);
    Q_INVOKABLE bool copyRoomCode() const;
    PeerManager *getPeerManager() const {
        return peerManager;
    }
    Q_INVOKABLE void toggleMic();
    Q_INVOKABLE void toggleCamera();
    Q_INVOKABLE void leaveCall();
  public slots:
    void micToggleConfirmed(bool enable);
    void cameraToggleConfirmed(bool enable);
    void mediaError(const QString code, const QString msg);
  private slots:
    // для WebSockets
    void handleMessage(const QJsonObject &message);
    void handleSocketDisconnected();
    void handleError(const QString &errorStr);
    // для WebRTC
    void handleLocalDescriptionReady(const QString &peerId, const QString &type, const QString &sdp);
    void handleLocalIceCandidateReady(const QString &peerId, const QString &candidate, const QString &sdpMid);
    void handlePeerStateChanged(const QString &peerId, const QString &state);
    void handlePeerConnectionFailed(const QString &peerId, PeerManager::Failure failure);

  private:
    QString id;
    QString currentRoomId;
    QString pendingJoinRoomId;
    QUrl signalingUrl;
    QUrl roomUrl;
    ConnState connState;
    bool micEnabled;
    bool speaking = false;
    bool cameraEnabled;
    SignalClient *sigClient;
    PeerManager *peerManager;
    PeerModel *peerModel;
    ChatController *chatController;
    QNetworkAccessManager *networkManager;
    QPointer<QNetworkReply> createRoomReply;
    QPointer<QNetworkReply> turnReply;
    QPointer<AuthClient> authClient;
    QHash<QString, QString> peerStates;
    QSet<QString> reportedPeerErrors;
    bool intentionalLeave = false;
    bool roomJoined = false;

    // контроллеры
    void handleJoined(const QJsonObject &message);
    void handlePeerJoined(const QString &peerId, const QString &name, const QJsonObject &message);
    void handlePeerLeft(const QString &peerId, const QJsonObject &message);
    void handleStateChanged(const QString &peerId, const QJsonObject &message);
    void handleOffer(const QString &peerId, const QJsonObject &message);
    void handleAnswer(const QString &peerId, const QJsonObject &message);
    void handleIce(const QString &peerId, const QJsonObject &message);
    void handleServerError(const QJsonObject &message);
    // взаимодействие с PeerManager
    bool createPeerForParticipant(const QString &peerId, bool initiateOffer);
    void sendPeerMessage(const QString &to, const QJsonObject &message);
    void sendMediaState(const QString &media, bool enabled);
    void clearPeerConnections();
    void updatePeerConnectionState();
    void reportPeerError(const QString &peerId, const QString &code, const QString &message);
    bool configureTurn(const QJsonObject &credentials);
    // статус
    void setState(ConnState state);
    void setRoomJoined(bool joined);
};
#endif
