#ifndef CHATCONTROLLER_H
#define CHATCONTROLLER_H

#include "models/ChatModel.h"

#include <QAbstractItemModel>
#include <QHash>
#include <QObject>
#include <QString>

#include <memory>

namespace rtc {
class DataChannel;
class PeerConnection;
} // namespace rtc

class ChatController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *messages READ messages CONSTANT)
  public:
    ChatController(QObject *parent = nullptr);
    ~ChatController() override;
    QAbstractItemModel *messages() const;
    void setUsername(const QString &username);
    void preparePeer(const QString &peerId, const std::shared_ptr<rtc::PeerConnection> &connection, bool initiator);
    void removePeer(const QString &peerId);
    void clear();
    Q_INVOKABLE bool sendMessage(const QString &text);
  signals:
    void errorOccurred(const QString &message, const QString &peerId);

  private:
    void registerChannel(const QString &peerId, const std::shared_ptr<rtc::DataChannel> &channel);
    void handleIncomingMessage(const QString &peerId, const QString &json);
    ChatModel *chatModel;
    QString username;
    QHash<QString, std::shared_ptr<rtc::DataChannel>> channels;
    QHash<QString, std::weak_ptr<rtc::PeerConnection>> connections;
    static constexpr int MaxMessageLength = 500;
};
#endif
