#include "CallHttpFixture.h"
#include "auth/AuthClient.h"
#include "call/CallController.h"
#include "call/PeerManager.h"
#include "models/PeerModel.h"
#include "net/SignalClient.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>
#include <QWebSocketServer>
#include <atomic>

class CallTest : public QObject {
    Q_OBJECT
  private slots:
    void roomCreation() {
        CallHttpFixture http;
        QVERIFY(http.listen(QHostAddress::LocalHost));
        QWebSocketServer ws("room test", QWebSocketServer::NonSecureMode);
        QVERIFY(ws.listen(QHostAddress::LocalHost));
        QTemporaryDir dir;
        AuthClient auth({http.url(), 1000, dir.filePath("auth.ini")});
        auth.login("a@example.com", "password");
        QTRY_COMPARE(auth.state(), AuthClient::Authenticated);
        CallController controller(QUrl(QStringLiteral("ws://127.0.0.1:%1/ws").arg(ws.serverPort())), &auth, nullptr,
                                  http.url("/room"));
        QSignalSpy errors(&controller, &CallController::errorOccurred);
        QSignalSpy connections(&ws, &QWebSocketServer::newConnection);
        controller.createRoom();
        controller.createRoom();
        QTRY_COMPARE(connections.size(), 1);
        QCOMPARE(http.roomRequests, 1);
        QVERIFY(http.roomRequest.toLower().contains("authorization: bearer test-token"));
        QCOMPARE(http.turnRequests, 1);
        QVERIFY(http.turnRequest.toLower().contains("authorization: bearer test-token"));
        auto *socket = ws.nextPendingConnection();
        QVERIFY(socket);
        const QUrlQuery query(socket->requestUrl());
        QCOMPARE(query.queryItemValue("room_id"), QStringLiteral("created-room"));
        QVERIFY(!query.hasQueryItem("peer_id"));
        QCOMPARE(controller.roomId(), QStringLiteral("created-room"));
        QVERIFY(errors.isEmpty());
        controller.leaveCall();
        controller.joinRoom("next-room");
        QTRY_COMPARE(connections.size(), 2);
        QCOMPARE(http.turnRequests, 2);
        auto *nextSocket = ws.nextPendingConnection();
        QVERIFY(nextSocket);
        QCOMPARE(QUrlQuery(nextSocket->requestUrl()).queryItemValue("room_id"), QStringLiteral("next-room"));
        controller.leaveCall();
    }

    void roomCreationErrorsAndLogout() {
        CallHttpFixture http;
        QVERIFY(http.listen(QHostAddress::LocalHost));
        QTemporaryDir dir;
        AuthClient auth({http.url(), 1000, dir.filePath("auth.ini")});
        auth.login("a@example.com", "password");
        QTRY_COMPARE(auth.state(), AuthClient::Authenticated);
        CallController controller(QUrl("ws://127.0.0.1:1/ws"), &auth, nullptr, http.url("/room"));
        QSignalSpy errors(&controller, &CallController::errorOccurred);
        http.roomStatus = 500;
        controller.createRoom();
        QTRY_COMPARE(errors.size(), 1);
        QCOMPARE(errors.last().at(0).toString(), QStringLiteral("create_room_error"));
        http.roomStatus = 200;
        http.roomBody = "{}";
        controller.createRoom();
        QTRY_COMPARE(errors.size(), 2);
        QCOMPARE(errors.last().at(0).toString(), QStringLiteral("server_error"));
        http.delayRoom = true;
        controller.createRoom();
        QTRY_VERIFY(http.delayed);
        auth.logout();
        CallHttpFixture::respond(http.delayed, 200, R"({"room_id":"late"})");
        QTRY_COMPARE(auth.state(), AuthClient::SignedOut);
        QTest::qWait(100);
        QCOMPARE(controller.getState(), CallController::Idle);
        QCOMPARE(controller.roomId(), QString());
        QCOMPARE(errors.size(), 2);
    }

    void turnFailureRetryAndCancellation() {
        CallHttpFixture http;
        QVERIFY(http.listen(QHostAddress::LocalHost));
        QWebSocketServer ws("TURN test", QWebSocketServer::NonSecureMode);
        QVERIFY(ws.listen(QHostAddress::LocalHost));
        QTemporaryDir dir;
        AuthClient auth({http.url(), 1000, dir.filePath("auth.ini")});
        auth.login("a@example.com", "password");
        QTRY_COMPARE(auth.state(), AuthClient::Authenticated);
        CallController controller(QUrl(QStringLiteral("ws://127.0.0.1:%1/ws").arg(ws.serverPort())), &auth);
        QSignalSpy errors(&controller, &CallController::errorOccurred);
        QSignalSpy connections(&ws, &QWebSocketServer::newConnection);

        http.turnStatus = 500;
        controller.joinRoom("room");
        QTRY_COMPARE(errors.size(), 1);
        QCOMPARE(errors.last().at(0).toString(), QStringLiteral("turn_credentials_error"));
        QCOMPARE(controller.getState(), CallController::Error);
        QVERIFY(connections.isEmpty());

        http.turnStatus = 200;
        const auto validBody = http.turnBody;
        http.turnBody.replace("2099-", "2000-");
        controller.joinRoom("room");
        QTRY_COMPARE(errors.size(), 2);
        QVERIFY(connections.isEmpty());

        http.turnBody = validBody;
        http.delayTurn = true;
        controller.joinRoom("room");
        QTRY_COMPARE(http.turnRequests, 3);
        QCOMPARE(controller.getState(), CallController::Connecting);
        QVERIFY(connections.isEmpty());
        controller.leaveCall();
        QCOMPARE(controller.getState(), CallController::Idle);

        http.delayTurn = false;
        controller.joinRoom("room");
        QTRY_COMPARE(connections.size(), 1);
        QCOMPARE(http.turnRequests, 4);
        QCOMPARE(errors.size(), 2);
        controller.leaveCall();

        http.delayTurn = true;
        controller.joinRoom("room");
        QTRY_COMPARE(http.turnRequests, 5);
        auth.logout();
        QTRY_COMPARE(auth.state(), AuthClient::SignedOut);
        QCOMPARE(controller.getState(), CallController::Idle);
        QCOMPARE(connections.size(), 1);
        QCOMPARE(errors.size(), 2);
    }

    void invalidJson() {
        SignalClient client;
        QSignalSpy errors(&client, &SignalClient::socketError);
        QSignalSpy messages(&client, &SignalClient::messageReceived);
        QVERIFY(QMetaObject::invokeMethod(&client, "onMessageReceived", Q_ARG(QString, QStringLiteral("{"))));
        QVERIFY(QMetaObject::invokeMethod(&client, "onMessageReceived", Q_ARG(QString, QStringLiteral("[]"))));
        QVERIFY(QMetaObject::invokeMethod(&client, "onMessageReceived",
                                          Q_ARG(QString, QStringLiteral("{\"type\":\"joined\"}"))));
        QCOMPARE(errors.size(), 2);
        QCOMPARE(messages.size(), 1);
    }

    void signalingContract() {
        QWebSocketServer server(QStringLiteral("fixture"), QWebSocketServer::NonSecureMode);
        QVERIFY(server.listen(QHostAddress::LocalHost));
        CallHttpFixture http;
        QVERIFY(http.listen(QHostAddress::LocalHost));
        QTemporaryDir dir;
        AuthClient auth({http.url(), 1000, dir.filePath("auth.ini")});
        auth.login("a@example.com", "password");
        QTRY_COMPARE(auth.state(), AuthClient::Authenticated);
        CallController controller(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(server.serverPort())), &auth);
        auto client = controller.findChild<SignalClient *>();
        auto model = controller.findChild<PeerModel *>();
        QVERIFY(client && model);
        QSignalSpy connected(&server, &QWebSocketServer::newConnection);
        QSignalSpy clientConnected(client, &SignalClient::socketConnected);
        controller.joinRoom("room");
        QTRY_COMPARE(connected.size(), 1);
        QTRY_COMPARE(clientConnected.size(), 1);
        auto socket = server.nextPendingConnection();
        QVERIFY(socket);
        QSignalSpy outgoing(socket, &QWebSocket::textMessageReceived);
        // Test message dispatch without requiring a server-side implementation.
        QVERIFY(QMetaObject::invokeMethod(&controller, "handleMessage",
                                          Q_ARG(QJsonObject, (QJsonObject{{"type", "joined"}}))));
        QVERIFY(QMetaObject::invokeMethod(
            &controller, "handleMessage",
            Q_ARG(QJsonObject, (QJsonObject{{"type", "peer-joined"}, {"peer_id", "remote"}, {"name", "Peer"}}))));
        QCOMPARE(model->rowCount(), 1);
        QVERIFY(QMetaObject::invokeMethod(
            &controller, "handleMessage",
            Q_ARG(QJsonObject,
                  (QJsonObject{
                      {"type", "state-changed"}, {"peer_id", "remote"}, {"media", "audio"}, {"enabled", true}}))));
        QCOMPARE(model->data(model->index(0), PeerModel::MicRole).toBool(), true);
        QVERIFY(QMetaObject::invokeMethod(
            &controller, "handleLocalDescriptionReady", Q_ARG(QString, QStringLiteral("remote")),
            Q_ARG(QString, QStringLiteral("offer")), Q_ARG(QString, QStringLiteral("sdp-fixture"))));
        QTRY_COMPARE(outgoing.size(), 1);
        const auto message = QJsonDocument::fromJson(outgoing.takeFirst().at(0).toString().toUtf8()).object();
        QCOMPARE(message.value("target_id").toString(), QStringLiteral("remote"));
        QCOMPARE(message.value("payload").toObject().value("sdp").toString(), QStringLiteral("sdp-fixture"));
        QVERIFY(!message.contains("peer_id"));
        controller.leaveCall();
        QCOMPARE(controller.getState(), CallController::Idle);
    }

    void iceLimitAndConfiguration() {
        PeerManager manager;
        rtc::Configuration config;
        config.iceTransportPolicy = rtc::TransportPolicy::Relay;
        QVERIFY(!manager.setConfiguration(config));
        config.iceServers.emplace_back("turn.example.org", 3478, "user", "password");
        QVERIFY(manager.setConfiguration(config));
        QVERIFY(manager.createPeer("a"));
        QVERIFY(!manager.setConfiguration(config));
        QSignalSpy errors(&manager, &PeerManager::peerError);
        for (int i = 0; i < 257; ++i)
            manager.handleIce("a", "candidate", "0");
        QCOMPARE(errors.size(), 1);
        manager.removePeer("a");
        manager.handleIce("a", "candidate", "0");
        QCOMPARE(errors.size(), 2);
    }

    void transport() {
        PeerManager a, b;
        rtc::Configuration config;
        QVERIFY(a.setConfiguration(config));
        QVERIFY(b.setConfiguration(config));
        std::atomic_bool gotA{false}, gotB{false}, openA{false}, openB{false};
        std::shared_ptr<rtc::DataChannel> outgoing, incoming;
        auto setup = [](const std::shared_ptr<rtc::DataChannel> &channel, std::atomic_bool &open,
                        std::atomic_bool &received, const std::string &expected) {
            channel->onOpen([&open]() { open = true; });
            channel->onMessage([&received, expected](rtc::message_variant message) {
                if (auto text = std::get_if<std::string>(&message); text && *text == expected)
                    received = true;
            });
        };
        QObject::connect(&a, &PeerManager::localDescriptionReady, &b,
                         [&b](const QString &, const QString &, const QString &sdp) { b.handleOffer("a", sdp); });
        QObject::connect(&b, &PeerManager::localDescriptionReady, &a,
                         [&a](const QString &, const QString &, const QString &sdp) { a.handleAnswer("b", sdp); });
        QObject::connect(
            &a, &PeerManager::localIceCandidateReady, &b,
            [&b](const QString &, const QString &candidate, const QString &mid) { b.handleIce("a", candidate, mid); });
        QObject::connect(
            &b, &PeerManager::localIceCandidateReady, &a,
            [&a](const QString &, const QString &candidate, const QString &mid) { a.handleIce("b", candidate, mid); });
        for (int round = 0; round < 2; ++round) {
            gotA = false;
            gotB = false;
            openA = false;
            openB = false;
            auto left = a.createPeer("b");
            auto right = b.createPeer("a");
            QVERIFY(left && right);
            QCOMPARE(a.createPeer("b"), left);
            right->onDataChannel([&](std::shared_ptr<rtc::DataChannel> channel) {
                incoming = channel;
                setup(channel, openB, gotB, "ping");
            });
            outgoing = left->createDataChannel("transport-test");
            setup(outgoing, openA, gotA, "pong");
            a.createOffer("b");
            QTRY_VERIFY_WITH_TIMEOUT(openA && openB, 15000);
            QCOMPARE(left->state(), rtc::PeerConnection::State::Connected);
            QCOMPARE(right->state(), rtc::PeerConnection::State::Connected);
            QVERIFY(outgoing->send(std::string("ping")));
            QTRY_VERIFY_WITH_TIMEOUT(gotB, 5000);
            QVERIFY(incoming->send(std::string("pong")));
            QTRY_VERIFY_WITH_TIMEOUT(gotA, 5000);
            a.closeAll();
            b.closeAll();
            outgoing.reset();
            incoming.reset();
        }
    }
};

QTEST_GUILESS_MAIN(CallTest)
#include "CallTest.moc"
