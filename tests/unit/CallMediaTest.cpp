#include "media/CallMedia.h"
#include "CallHttpFixture.h"
#include "auth/AuthClient.h"
#include "call/CallController.h"
#include "media/AudioManager.h"
#include "media/LocalCameraManager.h"
#include "media/OpusFrameEncoder.h"
#include "models/ChatModel.h"

#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>
#include <QWebSocketServer>
#include <cmath>
#include <juice/juice.h>
#include <numbers>
#include <utility>

namespace {
class TurnFixture {
  public:
    bool start() {
        juice_server_credentials_t credentials{"loopback", "fixture-only", 20};
        juice_server_config_t config{};
        config.bind_address = "127.0.0.1";
        config.external_address = "127.0.0.1";
        config.credentials = &credentials;
        config.credentials_count = 1;
        config.max_allocations = 20;
        config.realm = "MeetPlace test";
        turn.reset(juice_server_create(&config));
        if (!turn || juice_server_get_port(turn.get()) == 0)
            return false;
        http.turnBody = CallHttpFixture::turnCredentials(juice_server_get_port(turn.get()));
        return http.listen(QHostAddress::LocalHost) && settings.isValid();
    }

    AuthClient::Configuration authConfig(const QString &name) const {
        return {http.url(), 1000, settings.filePath(name + ".ini")};
    }

    CallHttpFixture http;

  private:
    std::unique_ptr<juice_server_t, decltype(&juice_server_destroy)> turn{nullptr, juice_server_destroy};
    QTemporaryDir settings;
};

class SignalingFixture : public QWebSocketServer {
  public:
    SignalingFixture(QStringList peerIds = {"user1", "user2"})
        : QWebSocketServer(QStringLiteral("media test"), NonSecureMode), peerIds(std::move(peerIds)) {
        connect(this, &QWebSocketServer::newConnection, this, [this] {
            auto *socket = nextPendingConnection();
            socket->setParent(this);
            QString id;
            for (const auto &candidate : std::as_const(this->peerIds)) {
                if (!peers.contains(candidate)) {
                    id = candidate;
                    break;
                }
            }
            QJsonArray existing;
            for (auto it = peers.cbegin(); it != peers.cend(); ++it) {
                existing.append(QJsonObject{{"peer_id", it.key()}, {"name", it.key()}});
                send(it.value(), {{"type", "peer-joined"}, {"peer_id", id}, {"name", id}});
            }
            peers.insert(id, socket);
            send(socket, {{"type", "joined"}, {"peer_id", id}, {"peers", existing}});
            connect(socket, &QWebSocket::disconnected, this, [this, id, socket] {
                peers.remove(id);
                for (auto *peer : std::as_const(peers))
                    send(peer, {{"type", "peer-left"}, {"peer_id", id}});
                socket->deleteLater();
            });
            connect(socket, &QWebSocket::textMessageReceived, this, [this, id](const QString &text) {
                auto message = QJsonDocument::fromJson(text.toUtf8()).object();
                if (message.value("type") == QStringLiteral("state-changed")) {
                    for (auto it = peers.cbegin(); it != peers.cend(); ++it)
                        if (it.key() != id)
                            send(it.value(), message);
                    return;
                }
                if (auto *target = peers.value(message.value("target_id").toString())) {
                    message["peer_id"] = id;
                    send(target, message);
                }
            });
        });
    }

  private:
    static void send(QWebSocket *socket, const QJsonObject &message) {
        socket->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
    }
    QHash<QString, QWebSocket *> peers;
    QStringList peerIds;
};
} // namespace

class CallMediaTest : public QObject {
    Q_OBJECT
  private slots:
    void chatMesh() {
        TurnFixture backend;
        QVERIFY(backend.start());
        SignalingFixture fixture({"a", "b", "c", "d"});
        QVERIFY(fixture.listen(QHostAddress::LocalHost));
        const QUrl url(QStringLiteral("ws://127.0.0.1:%1/ws").arg(fixture.serverPort()));
        AuthClient authA(backend.authConfig("a")), authB(backend.authConfig("b")), authC(backend.authConfig("c")),
            authD(backend.authConfig("d"));
        for (auto *auth : {&authA, &authB, &authC, &authD}) {
            auth->login("test@example.com", "password");
            QTRY_VERIFY(auth->authenticated());
        }
        CallController a(url, &authA), b(url, &authB), c(url, &authC), d(url, &authD);
        QSignalSpy errors(a.chat(), &ChatController::errorOccurred);
        QVERIFY(!a.chat()->sendMessage("no peers"));
        QCOMPARE(errors.size(), 1);
        QCOMPARE(errors.last().at(0).toString(), QStringLiteral("Не удалось отправить сообщение."));
        QVERIFY(!a.chat()->sendMessage(QString(501, 'x')));
        QCOMPARE(errors.size(), 2);
        QCOMPARE(errors.last().at(0).toString(), QStringLiteral("Сообщение не должно превышать 500 символов."));
        a.joinRoom("chat-test-room");
        QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
        b.joinRoom("chat-test-room");
        QTRY_COMPARE_WITH_TIMEOUT(b.getState(), CallController::Connected, 15000);
        c.joinRoom("chat-test-room");
        QTRY_COMPARE_WITH_TIMEOUT(c.getState(), CallController::Connected, 15000);
        d.joinRoom("chat-test-room");
        QTRY_COMPARE_WITH_TIMEOUT(d.getState(), CallController::Connected, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(a.participants()->rowCount(), 3, 10000);
        QTest::qWait(1500); // PeerConnection being connected precedes DataChannel opening.
        errors.clear();
        QVERIFY(a.chat()->sendMessage("Привет"));
        for (auto *call : {&a, &b, &c, &d}) {
            QTRY_COMPARE_WITH_TIMEOUT(call->chat()->messages()->rowCount(), 1, 10000);
            auto *model = call->chat()->messages();
            QCOMPARE(model->data(model->index(0, 0), ChatModel::TextRole).toString(), QStringLiteral("Привет"));
            QCOMPARE(model->data(model->index(0, 0), ChatModel::IsOwnRole).toBool(), call == &a);
            QCOMPARE(model->data(model->index(0, 0), ChatModel::IdRole),
                     a.chat()->messages()->data(a.chat()->messages()->index(0, 0), ChatModel::IdRole));
        }
        QVERIFY(errors.isEmpty());
        // One peer remains in the room but its channel to the sender is closed.
        a.chat()->removePeer("d");
        QVERIFY(a.chat()->sendMessage(QString(500, 'x')));
        QTRY_COMPARE_WITH_TIMEOUT(b.chat()->messages()->rowCount(), 2, 10000);
        QTRY_COMPARE_WITH_TIMEOUT(c.chat()->messages()->rowCount(), 2, 10000);
        QVERIFY(errors.isEmpty());
        QCOMPARE(d.chat()->messages()->rowCount(), 1);
        d.leaveCall();
        QCOMPARE(d.chat()->messages()->rowCount(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(a.participants()->rowCount(), 2, 10000);
        d.joinRoom("chat-test-room");
        QTRY_COMPARE_WITH_TIMEOUT(d.getState(), CallController::Connected, 15000);
        QTest::qWait(300);
        QCOMPARE(d.chat()->messages()->rowCount(), 0);
        d.leaveCall();
        a.leaveCall();
        b.leaveCall();
        c.leaveCall();
    }

    void chatModelDeduplicates() {
        ChatModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        const ChatMessage message{"id", "text", 123, "name", false};
        QVERIFY(model.addMessage(message));
        QVERIFY(!model.addMessage(message));
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(inserted.size(), 1);
        model.clear();
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(model.addMessage(message));
        void microphoneThresholdHoldsAndSkipsQuietFrames() {
            OpusFrameEncoder encoder;
            std::array<std::int16_t, OpusCodec::FrameSamples> quiet, loud;
            quiet.fill(200);
            loud.fill(4000);
            constexpr float threshold = 0.05f;

            auto frames = encoder.push(quiet, threshold);
            QCOMPARE(frames.size(), 1u);
            QVERIFY(frames.front().packet.empty());
            QVERIFY(!frames.front().speaking);

            frames = encoder.push(loud, threshold);
            QCOMPARE(frames.size(), 1u);
            QVERIFY(!frames.front().packet.empty());
            QVERIFY(frames.front().speaking);

            for (int i = 0; i < 13; ++i) {
                frames = encoder.push(quiet, threshold);
                QCOMPARE(frames.size(), 1u);
                QVERIFY(!frames.front().packet.empty());
                QVERIFY(frames.front().speaking);
            }
            frames = encoder.push(quiet, threshold);
            QVERIFY(frames.front().packet.empty());
            QVERIFY(!frames.front().speaking);

            frames = encoder.push(loud, threshold);
            QVERIFY(!frames.front().packet.empty());
            QCOMPARE(frames.front().timestamp, 16u * OpusCodec::FrameSamples);

            OpusFrameEncoder unfiltered;
            frames = unfiltered.push(quiet);
            QVERIFY(!frames.front().packet.empty());
            QVERIFY(!frames.front().speaking);
        }

        void multipleRemoteVideoOutputs() {
            TurnFixture backend;
            QVERIFY(backend.start());
            SignalingFixture fixture({"a", "b", "c"});
            QVERIFY(fixture.listen(QHostAddress::LocalHost));
            const QUrl url(QStringLiteral("ws://127.0.0.1:%1/ws").arg(fixture.serverPort()));
            AudioManager audioA, audioB, audioC;
            LocalCameraManager cameraA, cameraB, cameraC;
            AuthClient authA(backend.authConfig("a")), authB(backend.authConfig("b")), authC(backend.authConfig("c"));
            for (auto *auth : {&authA, &authB, &authC}) {
                auth->login("test@example.com", "password");
                QTRY_VERIFY(auth->authenticated());
            }
            CallController a(url, &authA), b(url, &authB), c(url, &authC);
            CallMedia mediaA(a, audioA, cameraA), mediaB(b, audioB, cameraB), mediaC(c, audioC, cameraC);
            QVideoSink outputB, outputC;
            mediaA.attachRemoteVideoOutput("b", &outputB);
            mediaA.attachRemoteVideoOutput("c", &outputC);
            const QString room = "media-test-room";
            a.joinRoom(room);
            QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
            b.joinRoom(room);
            QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::Connected, 15000);
            c.joinRoom(room);
            QTRY_COMPARE_WITH_TIMEOUT(a.participants()->rowCount(), 2, 10000);
            QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::Connected, 15000);
            QTRY_COMPARE_WITH_TIMEOUT(c.getState(), CallController::Connected, 15000);
            b.cameraToggleConfirmed(true);
            c.cameraToggleConfirmed(true);
            QImage blue(320, 180, QImage::Format_RGBA8888), red(120, 160, QImage::Format_RGBA8888);
            blue.fill(Qt::blue);
            red.fill(Qt::red);
            for (int i = 0; i < 100 && (!outputB.videoFrame().isValid() || !outputC.videoFrame().isValid()); ++i) {
                emit cameraB.videoFrameAvailable(QVideoFrame(blue));
                emit cameraC.videoFrameAvailable(QVideoFrame(red));
                QTest::qWait(35);
            }
            QVERIFY(outputB.videoFrame().isValid());
            QVERIFY(outputC.videoFrame().isValid());
            const auto blueFrame = outputB.videoFrame().toImage();
            const auto redFrame = outputC.videoFrame().toImage();
            QCOMPARE(blueFrame.size(), QSize(160, 120));
            QCOMPARE(redFrame.size(), QSize(160, 120));
            for (const auto &point : {QPoint(0, 0), QPoint(80, 60), QPoint(159, 119)}) {
                const QColor bColor = blueFrame.pixelColor(point);
                const QColor cColor = redFrame.pixelColor(point);
                QVERIFY(bColor.blue() > 100 && bColor.blue() > bColor.red());
                QVERIFY(cColor.red() > 100 && cColor.red() > cColor.blue());
            }
            b.cameraToggleConfirmed(false);
            QTRY_VERIFY(!mediaA.remoteVideoAvailableForPeer("b"));
            QVERIFY(!outputB.videoFrame().isValid());
            QVERIFY(mediaA.remoteVideoAvailableForPeer("c"));
            QVERIFY(outputC.videoFrame().isValid());
            b.leaveCall();
            QTRY_COMPARE_WITH_TIMEOUT(a.participants()->rowCount(), 1, 10000);
            QVERIFY(mediaA.remoteVideoAvailableForPeer("c"));
            c.leaveCall();
            a.leaveCall();
        }

        void callsAndRejoin() {
            TurnFixture backend;
            QVERIFY(backend.start());
            SignalingFixture fixture;
            QVERIFY(fixture.listen(QHostAddress::LocalHost));
            const QUrl url(QStringLiteral("ws://127.0.0.1:%1/ws").arg(fixture.serverPort()));
            AudioManager audioA, audioB;
            LocalCameraManager cameraA, cameraB;
            AuthClient authA(backend.authConfig("a")), authB(backend.authConfig("b"));
            for (auto *auth : {&authA, &authB}) {
                auth->login("test@example.com", "password");
                QTRY_VERIFY(auth->authenticated());
            }
            CallController a(url, &authA), b(url, &authB);
            CallMedia mediaA(a, audioA, cameraA), mediaB(b, audioB, cameraB);
            for (auto *call : {&a, &b}) {
                connect(call, &CallController::errorOccurred, this,
                        [](const QString &code, const QString &message) { qWarning() << code << message; });
            }
            QSignalSpy audioAtA(&mediaA, &CallMedia::audioFrameDecoded);
            QSignalSpy audioAtB(&mediaB, &CallMedia::audioFrameDecoded);
            QAudioFormat format;
            format.setSampleRate(48000);
            format.setChannelCount(1);
            format.setSampleFormat(QAudioFormat::Int16);
            const QByteArray pcm(1922, '\0');
            QImage image(160, 120, QImage::Format_RGBA8888);
            image.fill(Qt::cyan);
            const QVideoFrame frame(image);
            const QString room = "media-test-room";
            a.joinRoom(room);
            QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
            a.micToggleConfirmed(true);
            a.cameraToggleConfirmed(true);
            const auto remoteState = [](const CallController &call, PeerModel::PeerRoles role) {
                const auto *model = call.participants();
                return model->data(model->index(0, 0), role).toBool();
            };
            for (int round = 0; round < 2; ++round) {
                audioAtA.clear();
                audioAtB.clear();
                b.joinRoom(room);
                QTRY_VERIFY_WITH_TIMEOUT(
                    a.getState() == CallController::Connected || a.getState() == CallController::Disconnected, 15000);
                QCOMPARE(a.getState(), CallController::Connected);
                QTRY_COMPARE_WITH_TIMEOUT(b.getState(), CallController::Connected, 15000);
                QCOMPARE(backend.http.turnRequests, round + 2);
                for (const auto &[call, id] : {std::pair{&a, "user2"}, std::pair{&b, "user1"}}) {
                    rtc::Candidate local, remote;
                    const auto peer = call->getPeerManager()->createPeer(QString::fromLatin1(id));
                    QVERIFY(peer && peer->getSelectedCandidatePair(&local, &remote));
                    QCOMPARE(local.type(), rtc::Candidate::Type::Relayed);
                    QCOMPARE(remote.type(), rtc::Candidate::Type::Relayed);
                }
                QTRY_VERIFY(remoteState(b, PeerModel::MicRole));
                QTRY_VERIFY(remoteState(b, PeerModel::CameraRole));
                QVERIFY(!remoteState(a, PeerModel::MicRole));
                QVERIFY(!remoteState(a, PeerModel::CameraRole));
                b.micToggleConfirmed(true);
                b.cameraToggleConfirmed(true);
                QTRY_VERIFY(remoteState(a, PeerModel::MicRole));
                QTRY_VERIFY(remoteState(a, PeerModel::CameraRole));
                for (int i = 0; i < 100; ++i) {
                    emit audioA.pcmAvailable(pcm, format);
                    emit audioB.pcmAvailable(pcm, format);
                    emit cameraA.videoFrameAvailable(frame);
                    emit cameraB.videoFrameAvailable(frame);
                    QTest::qWait(35);
                    if (audioAtA.size() >= 5 && audioAtB.size() >= 5 && mediaA.remoteVideo()->videoFrame().isValid() &&
                        mediaB.remoteVideo()->videoFrame().isValid())
                        break;
                }
                for (const auto *received : {&audioAtA, &audioAtB}) {
                    QVERIFY2(received->size() >= 5,
                             qPrintable(QStringLiteral("Decoded audio A=%1 B=%2; decoded video A=%3 B=%4")
                                            .arg(audioAtA.size())
                                            .arg(audioAtB.size())
                                            .arg(mediaA.remoteVideo()->videoFrame().isValid())
                                            .arg(mediaB.remoteVideo()->videoFrame().isValid())));
                    QCOMPARE(quint32(received->at(1).at(1).toUInt() - received->at(0).at(1).toUInt()), 960u);
                }
                QCOMPARE(mediaA.remoteVideo()->videoFrame().size(), image.size());
                QCOMPARE(mediaB.remoteVideo()->videoFrame().size(), image.size());
                QVERIFY(mediaA.localVideoAvailable());
                QVERIFY(mediaB.localVideoAvailable());
                QVERIFY(mediaA.remoteVideoAvailable());
                QVERIFY(mediaB.remoteVideoAvailable());

                QVERIFY(!a.isSpeaking());
                QVERIFY(!remoteState(b, PeerModel::SpeakingRole));
                std::array<std::int16_t, OpusCodec::FrameSamples> tone;
                for (std::size_t i = 0; i < tone.size(); ++i)
                    tone[i] = static_cast<std::int16_t>(8000 * std::sin(2 * std::numbers::pi * i / 120));
                const QByteArray voice(reinterpret_cast<const char *>(tone.data()), sizeof(tone));
                for (int i = 0; i < 5; ++i) {
                    emit audioB.pcmAvailable(voice, format);
                    QTest::qWait(20);
                }
                QVERIFY(b.isSpeaking());
                QTRY_VERIFY(remoteState(a, PeerModel::SpeakingRole));
                QTRY_VERIFY(!remoteState(a, PeerModel::SpeakingRole));
                QVERIFY(!b.isSpeaking());

                b.micToggleConfirmed(false);
                b.cameraToggleConfirmed(false);
                QTRY_VERIFY(!remoteState(a, PeerModel::MicRole));
                QTRY_VERIFY(!remoteState(a, PeerModel::CameraRole));
                QTRY_VERIFY(!mediaA.remoteVideoAvailable());
                QVERIFY(mediaB.remoteVideoAvailable());

                b.micToggleConfirmed(true);
                b.cameraToggleConfirmed(true);
                QTRY_VERIFY(remoteState(a, PeerModel::MicRole));
                QTRY_VERIFY(remoteState(a, PeerModel::CameraRole));
                QVERIFY(!mediaA.remoteVideoAvailable());
                for (int attempt = 0; attempt < 30 && !mediaA.remoteVideoAvailable(); ++attempt) {
                    emit cameraB.videoFrameAvailable(frame);
                    QTest::qWait(35);
                }
                QVERIFY(mediaA.remoteVideoAvailable());
                b.leaveCall();
                QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
                QVERIFY(!mediaA.remoteVideoAvailable());
                QVERIFY(!mediaB.remoteVideoAvailable());
                QVERIFY(!mediaB.localVideoAvailable());
            }
            a.leaveCall();
        }
    };

    QTEST_GUILESS_MAIN(CallMediaTest)
#include "CallMediaTest.moc"
