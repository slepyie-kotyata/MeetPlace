#include "ChatController.h"

#include "rtc/peerconnection.hpp"
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMetaObject>
#include <QUuid>

#include <cmath>
#include <variant>

ChatController::ChatController(QObject *parent) : QObject(parent), chatModel(new ChatModel(this)) {}

ChatController::~ChatController() {
    clear();
}

QAbstractItemModel *ChatController::messages() const {
    return chatModel;
}

void ChatController::setUsername(const QString &name) {
    username = name;
}

void ChatController::preparePeer(const QString &peerId, const std::shared_ptr<rtc::PeerConnection> &connection,
                                 bool initiator) {
    if (!connection || peerId.isEmpty()) {
        return;
    }
    removePeer(peerId);
    connections.insert(peerId, connection);
    try {
        if (initiator) {
            registerChannel(peerId, connection->createDataChannel("chat"));
        } else {
            const std::weak_ptr<rtc::PeerConnection> weakConnection = connection;
            connection->onDataChannel([this, peerId, weakConnection](std::shared_ptr<rtc::DataChannel> channel) {
                QMetaObject::invokeMethod(
                    this,
                    [this, peerId, weakConnection, channel] {
                        const auto current = connections.value(peerId).lock();
                        if (current && current == weakConnection.lock() && channel->label() == "chat") {
                            registerChannel(peerId, channel);
                        }
                    },
                    Qt::QueuedConnection);
            });
        }
    } catch (const std::exception &error) {
        qWarning() << "Could not create chat channel for peer" << peerId << error.what();
        emit errorOccurred(tr("Не удалось подключиться к чату."), peerId);
    }
}

void ChatController::registerChannel(const QString &peerId, const std::shared_ptr<rtc::DataChannel> &channel) {
    if (!channel || channels.contains(peerId)) {
        return;
    }
    channels.insert(peerId, channel);
    const std::weak_ptr<rtc::DataChannel> weakChannel = channel;
    channel->onMessage([this, peerId, weakChannel](rtc::message_variant data) {
        const auto text = std::get_if<std::string>(&data);
        const QString json = text ? QString::fromUtf8(text->data(), static_cast<qsizetype>(text->size())) : QString();
        QMetaObject::invokeMethod(
            this,
            [this, peerId, weakChannel, json] {
                const auto current = channels.value(peerId);
                if (current && current == weakChannel.lock()) {
                    handleIncomingMessage(peerId, json);
                }
            },
            Qt::QueuedConnection);
    });
}

bool ChatController::sendMessage(const QString &text) {
    if (text.size() > MaxMessageLength) {
        emit errorOccurred(tr("Сообщение не должно превышать %1 символов.").arg(MaxMessageLength), {});
        return false;
    }
    if (text.trimmed().isEmpty()) {
        return false;
    }

    const ChatMessage message{QUuid::createUuid().toString(QUuid::WithoutBraces), text,
                              QDateTime::currentSecsSinceEpoch(), username, true};
    const QJsonObject object{{"kind", "chat"},
                             {"id", message.id},
                             {"text", message.text},
                             {"ts", message.ts},
                             {"username", message.username}};
    const auto json = QJsonDocument(object).toJson(QJsonDocument::Compact).toStdString();
    bool sent = false;
    for (const auto &channel : channels) {
        if (!channel || !channel->isOpen()) {
            continue;
        }
        try {
            channel->send(json);
            sent = true;
        } catch (const std::exception &error) {
            qWarning() << "Failed to send chat message:" << error.what();
        }
    }
    if (!sent) {
        emit errorOccurred(tr("Не удалось отправить сообщение."), {});
        return false;
    }
    chatModel->addMessage(message);
    return true;
}

void ChatController::handleIncomingMessage(const QString &peerId, const QString &json) {
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        qWarning() << "Invalid chat JSON or non-object message from peer" << peerId << parseError.errorString();
        return;
    }
    const auto object = document.object();
    const auto id = object.value("id");
    const auto text = object.value("text");
    const auto timestamp = object.value("ts");
    const auto name = object.value("username");
    const double seconds = timestamp.toDouble(-1);
    if (object.value("kind") != QJsonValue("chat") || !id.isString() || QUuid(id.toString()).isNull() ||
        !text.isString() || text.toString().trimmed().isEmpty() || !timestamp.isDouble() || !std::isfinite(seconds) ||
        seconds < 0 || seconds > 253402300799.0 || std::floor(seconds) != seconds || !name.isString()) {
        qWarning() << "Invalid chat message from peer" << peerId;
        return;
    }
    if (text.toString().size() > MaxMessageLength) {
        qWarning() << "Incoming chat message exceeds maximum length from peer" << peerId;
        return;
    }
    chatModel->addMessage({QUuid(id.toString()).toString(QUuid::WithoutBraces), text.toString(),
                           static_cast<qint64>(seconds), name.toString(), false});
}

void ChatController::removePeer(const QString &peerId) {
    const auto connection = connections.take(peerId).lock();
    if (connection) {
        connection->onDataChannel(nullptr);
    }
    const auto channel = channels.take(peerId);
    if (channel) {
        channel->resetCallbacks();
        channel->close();
    }
}

void ChatController::clear() {
    const auto peerIds = connections.keys();
    for (const auto &peerId : peerIds) {
        removePeer(peerId);
    }
    chatModel->clear();
}
