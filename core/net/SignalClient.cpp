#include "SignalClient.h"
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkRequest>
#include <QObject>
#include <qlogging.h>

SignalClient::SignalClient(QObject *parent) : QObject(parent) {
    connect(&p_webSocket, &QWebSocket::connected, this, [this]() {
        qDebug() << "connected to socket";
        emit socketConnected();
    });
    connect(&p_webSocket, &QWebSocket::disconnected, this, &SignalClient::socketDisconnected);
    connect(&p_webSocket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit socketError(p_webSocket.errorString()); // отправляем CallController
    }); // реакция на ошибку, парсить json не надо, используем лямбду-функцию
    connect(&p_webSocket, &QWebSocket::textMessageReceived, this, &SignalClient::onMessageReceived);
};

void SignalClient::connectToServer(const QUrl &url, const QString &token) {
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + token.toUtf8());
    p_webSocket.open(request);
};

void SignalClient::disconnectFromServer() {
    p_webSocket.close();
    qDebug() << "disconnected from socket";
};

bool SignalClient::isActive() const {
    return p_webSocket.state() != QAbstractSocket::UnconnectedState;
}

void SignalClient::sendJson(const QJsonObject &json) {
    if (p_webSocket.state() != QAbstractSocket::ConnectedState) {
        emit socketError(QStringLiteral("Cannot send signaling message: socket is not connected"));
        return;
    }
    QJsonDocument doc(json);
    p_webSocket.sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
};

void SignalClient::onMessageReceived(const QString &message) {
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        emit socketError(QStringLiteral("Invalid signaling JSON or non-object message"));
        return;
    }
    if (doc.isObject()) {
        emit messageReceived(doc.object());
    }
};
