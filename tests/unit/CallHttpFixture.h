#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>

class CallHttpFixture : public QTcpServer {
  public:
    static QByteArray turnCredentials(quint16 port) {
        return QJsonDocument(QJsonObject{{"url", QStringLiteral("turn:127.0.0.1:%1?transport=udp").arg(port)},
                                         {"username", "loopback"},
                                         {"credential", "fixture-only"},
                                         {"expires_at", "2099-01-01T00:00:00.123456789Z"}})
            .toJson(QJsonDocument::Compact);
    }

    QByteArray roomBody = R"({"room_id":"created-room"})";
    QByteArray turnBody = turnCredentials(3478);
    int roomStatus = 200;
    int turnStatus = 200;
    int roomRequests = 0;
    int turnRequests = 0;
    QByteArray roomRequest;
    QByteArray turnRequest;
    bool delayRoom = false;
    bool delayTurn = false;
    QPointer<QTcpSocket> delayed;

    CallHttpFixture() {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (auto *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                    const auto data = socket->property("request").toByteArray() + socket->readAll();
                    socket->setProperty("request", data);
                    const int end = data.indexOf("\r\n\r\n");
                    if (end < 0)
                        return;
                    int length = 0;
                    for (const auto &line : data.left(end).split('\n'))
                        if (line.toLower().startsWith("content-length:"))
                            length = line.mid(15).trimmed().toInt();
                    if (data.size() < end + 4 + length)
                        return;
                    disconnect(socket, &QTcpSocket::readyRead, nullptr, nullptr);
                    if (data.startsWith("POST /room ")) {
                        ++roomRequests;
                        roomRequest = data;
                        if (delayRoom) {
                            delayed = socket;
                            return;
                        }
                        respond(socket, roomStatus, roomBody);
                    } else if (data.startsWith("POST /creds ")) {
                        ++turnRequests;
                        turnRequest = data;
                        if (!delayTurn)
                            respond(socket, turnStatus, turnBody);
                    } else if (data.startsWith("POST /auth/login ")) {
                        respond(socket, 200, R"({"token":"test-token","user":{"id":"local"}})");
                    } else {
                        respond(socket, 200, "{}");
                    }
                });
            }
        });
    }

    static void respond(QTcpSocket *socket, int status, const QByteArray &body) {
        socket->write("HTTP/1.1 " + QByteArray::number(status) + " Test\r\nContent-Length: " +
                      QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    QUrl url(const QString &path = {}) const {
        return QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(serverPort()).arg(path));
    }
};
