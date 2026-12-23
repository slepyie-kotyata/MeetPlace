#include "auth/AuthClient.h"

#include <QFile>
#include <QHostAddress>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

class AuthServer : public QTcpServer {
  public:
    QList<QByteArray> requests;
    int meStatus = 200;
    int loginStatus = 200;
    QByteArray loginBody = "{\"token\":\"secret-token\",\"user\":" + profile() + "}";
    bool delayMe = false;
    QPointer<QTcpSocket> delayed;

    AuthServer() {
        connect(this, &QTcpServer::newConnection, this, [this]() {
            while (auto *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                    QByteArray data = socket->property("request").toByteArray() + socket->readAll();
                    socket->setProperty("request", data);
                    const int headersEnd = data.indexOf("\r\n\r\n");
                    if (headersEnd < 0)
                        return;
                    int length = 0;
                    for (const auto &line : data.left(headersEnd).split('\n')) {
                        if (line.toLower().startsWith("content-length:"))
                            length = line.mid(15).trimmed().toInt();
                    }
                    if (data.size() < headersEnd + 4 + length)
                        return;
                    requests.append(data);
                    disconnect(socket, &QTcpSocket::readyRead, nullptr, nullptr);
                    if (data.startsWith("GET /api/auth/me") && delayMe) {
                        delayed = socket;
                        return;
                    }
                    if (data.startsWith("GET /api/auth/me")) {
                        respond(socket, meStatus, meStatus == 200 ? profile() : QByteArray());
                    } else if (data.startsWith("POST /api/auth/login")) {
                        respond(socket, loginStatus, loginBody);
                    } else {
                        respond(socket, 200, {});
                    }
                });
            }
        });
        if (!listen(QHostAddress::LocalHost))
            qFatal("Unable to start auth test server");
    }

    static QByteArray profile() {
        return R"({"id":"123","email":"a@example.com","username":"Alice"})";
    }
    static void respond(QTcpSocket *socket, int status, const QByteArray &body) {
        const QByteArray response = "HTTP/1.1 " + QByteArray::number(status) +
                                    " Test\r\nContent-Length: " + QByteArray::number(body.size()) +
                                    "\r\nConnection: close\r\n\r\n" + body;
        socket->write(response);
        socket->disconnectFromHost();
    }
    AuthClient::Configuration config(const QString &file) const {
        return {QUrl(QStringLiteral("http://127.0.0.1:%1/api").arg(serverPort())), 1000, file};
    }
};

class AuthClientTest : public QObject {
    Q_OBJECT
  private slots:
    void registerRestoreLogout();
    void invalidSessionIsRemoved();
    void networkFailurePreservesSession();
    void logoutCancelsRestore();
    void registrationLoginFailure();
    void invalidLoginResponse();
    void incompleteLoginResponse();
    void serverFailurePreservesSession();
    void logoutServerUnavailable();
};

void AuthClientTest::registerRestoreLogout() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AuthServer server;
    const auto config = server.config(dir.filePath("settings.ini"));
    {
        AuthClient client(config);
        QSignalSpy errors(&client, &AuthClient::errorOccurred);
        client.registerUser("a@example.com", "test-password");
        QTRY_COMPARE(client.state(), AuthClient::Authenticated);
        QCOMPARE(client.userId(), QStringLiteral("123"));
        QCOMPARE(client.sessionToken(), QStringLiteral("secret-token"));
        QCOMPARE(server.requests.size(), 2);
        QVERIFY(server.requests[0].startsWith("POST /api/auth/register "));
        QVERIFY(server.requests[1].startsWith("POST /api/auth/login "));
        QVERIFY(errors.isEmpty());
    }
    QFile file(config.settingsFilePath);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray settingsData = file.readAll();
    QVERIFY(settingsData.contains("secret-token"));
    QVERIFY(!settingsData.contains("test-password"));
    AuthClient client(config);
    client.restoreSession();
    QTRY_COMPARE(client.state(), AuthClient::Authenticated);
    QVERIFY(server.requests.last().toLower().contains("authorization: bearer secret-token"));
    QSignalSpy ending(&client, &AuthClient::sessionEnding);
    client.logout();
    QVERIFY(!client.authenticated());
    QVERIFY(client.sessionToken().isEmpty());
    QCOMPARE(ending.size(), 1);
    QTRY_COMPARE(client.state(), AuthClient::SignedOut);
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    QVERIFY(!settings.contains("auth/sessionToken"));
}

void AuthClientTest::invalidSessionIsRemoved() {
    QTemporaryDir dir;
    AuthServer server;
    server.meStatus = 401;
    const auto config = server.config(dir.filePath("settings.ini"));
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    settings.setValue("auth/sessionToken", "old-token");
    settings.sync();
    AuthClient client(config);
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.restoreSession();
    QTRY_COMPARE(errors.size(), 1);
    QCOMPARE(errors[0][0].toString(), QStringLiteral("auth_error"));
    QCOMPARE(errors[0][1].toString(), QStringLiteral("Срок действия сессии истёк. Войдите снова."));
    settings.sync();
    QVERIFY(!settings.contains("auth/sessionToken"));
}

void AuthClientTest::networkFailurePreservesSession() {
    QTemporaryDir dir;
    AuthServer server;
    const auto config = server.config(dir.filePath("settings.ini"));
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    settings.setValue("auth/sessionToken", "old-token");
    settings.sync();
    server.close();
    AuthClient client(config);
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.restoreSession();
    QTRY_COMPARE(errors.size(), 1);
    QCOMPARE(client.state(), AuthClient::SignedOut);
    settings.sync();
    QCOMPARE(settings.value("auth/sessionToken").toString(), QStringLiteral("old-token"));
    QVERIFY(server.listen(QHostAddress::LocalHost, config.baseUrl.port()));
    client.restoreSession();
    QTRY_COMPARE(client.state(), AuthClient::Authenticated);
}

void AuthClientTest::logoutCancelsRestore() {
    QTemporaryDir dir;
    AuthServer server;
    server.delayMe = true;
    const auto config = server.config(dir.filePath("settings.ini"));
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    settings.setValue("auth/sessionToken", "old-token");
    settings.sync();
    AuthClient client(config);
    client.restoreSession();
    QTRY_VERIFY(server.delayed);
    client.logout();
    if (server.delayed)
        AuthServer::respond(server.delayed, 200, AuthServer::profile());
    QTRY_COMPARE(client.state(), AuthClient::SignedOut);
    QVERIFY(!client.authenticated());
    QVERIFY(client.userId().isEmpty());
    settings.sync();
    QVERIFY(!settings.contains("auth/sessionToken"));
}

void AuthClientTest::registrationLoginFailure() {
    QTemporaryDir dir;
    AuthServer server;
    server.loginStatus = 401;
    AuthClient client(server.config(dir.filePath("settings.ini")));
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.registerUser("a@example.com", "password");
    QTRY_COMPARE(errors.size(), 1);
    QCOMPARE(errors[0][0].toString(), QStringLiteral("auth_error"));
    QCOMPARE(server.requests.size(), 2);
    QCOMPARE(client.state(), AuthClient::SignedOut);
}

void AuthClientTest::invalidLoginResponse() {
    QTemporaryDir dir;
    AuthServer server;
    server.loginBody = "not json";
    AuthClient client(server.config(dir.filePath("settings.ini")));
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.login("a@example.com", "password");
    QTRY_COMPARE(errors.size(), 1);
    QCOMPARE(errors[0][0].toString(), QStringLiteral("server_error"));
    QCOMPARE(errors[0][1].toString(), QStringLiteral("Внутренняя ошибка сервера."));
    QVERIFY(client.sessionToken().isEmpty());
}

void AuthClientTest::incompleteLoginResponse() {
    QTemporaryDir dir;
    AuthServer server;
    server.loginBody = R"({"token":"secret-token","user":{"id":"123"}})";
    AuthClient client(server.config(dir.filePath("settings.ini")));
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.login("a@example.com", "password");
    QTRY_COMPARE(client.state(), AuthClient::Authenticated);
    QCOMPARE(client.userId(), QStringLiteral("123"));
    QVERIFY(client.email().isEmpty());
    QVERIFY(client.username().isEmpty());
    QVERIFY(errors.isEmpty());
}

void AuthClientTest::serverFailurePreservesSession() {
    QTemporaryDir dir;
    AuthServer server;
    server.meStatus = 500;
    const auto config = server.config(dir.filePath("settings.ini"));
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    settings.setValue("auth/sessionToken", "old-token");
    settings.sync();
    AuthClient client(config);
    QSignalSpy errors(&client, &AuthClient::errorOccurred);
    client.restoreSession();
    QTRY_COMPARE(errors.size(), 1);
    QCOMPARE(errors[0][0].toString(), QStringLiteral("server_error"));
    settings.sync();
    QCOMPARE(settings.value("auth/sessionToken").toString(), QStringLiteral("old-token"));
}

void AuthClientTest::logoutServerUnavailable() {
    QTemporaryDir dir;
    AuthServer server;
    const auto config = server.config(dir.filePath("settings.ini"));
    AuthClient client(config);
    client.login("a@example.com", "password");
    QTRY_COMPARE(client.state(), AuthClient::Authenticated);
    server.close();
    client.logout();
    QVERIFY(!client.authenticated());
    QTRY_COMPARE(client.state(), AuthClient::SignedOut);
    QSettings settings(config.settingsFilePath, QSettings::IniFormat);
    QVERIFY(!settings.contains("auth/sessionToken"));
}

QTEST_GUILESS_MAIN(AuthClientTest)
#include "AuthClientTest.moc"
