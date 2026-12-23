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
    connect(&p_webSocket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError error) {
        qWarning() << "WebSocket error:" << error << p_webSocket.errorString();
        switch (error) {
        case QAbstractSocket::RemoteHostClosedError:
        case QAbstractSocket::NetworkError:
            emit socketError(tr("Соединение с сервером потеряно."));
            break;
        case QAbstractSocket::SocketTimeoutError:
            emit socketError(tr("Сервер не отвечает. Попробуйте ещё раз."));
            break;
        default:
            emit socketError(tr("Не удалось подключиться к серверу."));
            break;
        }
    });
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
        qWarning() << "Cannot send signaling message: socket is not connected";
        emit socketError(tr("Соединение с сервером потеряно."));
        return;
    }
    QJsonDocument doc(json);
    p_webSocket.sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
};

void SignalClient::onMessageReceived(const QString &message) {
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "Invalid signaling JSON or non-object message:" << error.errorString();
        emit socketError(tr("Внутренняя ошибка сервера."));
        return;
    }
    if (doc.isObject()) {
        emit messageReceived(doc.object());
    }
};
