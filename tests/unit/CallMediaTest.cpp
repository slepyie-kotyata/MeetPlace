#include "media/CallMedia.h"
#include "call/CallController.h"
#include "media/AudioManager.h"
#include "media/LocalCameraManager.h"

#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <QUrlQuery>
#include <QWebSocketServer>

namespace {
class SignalingFixture : public QWebSocketServer {
  public:
    SignalingFixture() : QWebSocketServer(QStringLiteral("media test"), NonSecureMode) {
        connect(this, &QWebSocketServer::newConnection, this, [this] {
            auto *socket = nextPendingConnection();
            socket->setParent(this);
            const auto id = QUrlQuery(socket->requestUrl()).queryItemValue("peer_id");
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
};
} // namespace

class CallMediaTest : public QObject {
    Q_OBJECT
  private slots:
    void callsAndRejoin() {
        SignalingFixture fixture;
        auto url = QUrl(qEnvironmentVariable("MEETPLACE_TEST_SIGNALING_URL"));
        if (url.isEmpty()) {
            QVERIFY(fixture.listen(QHostAddress::LocalHost));
            url = QUrl(QStringLiteral("ws://127.0.0.1:%1/ws").arg(fixture.serverPort()));
        }
        AudioManager audioA, audioB;
        LocalCameraManager cameraA, cameraB;
        CallController a(url), b(url);
        CallMedia mediaA(a, audioA, cameraA), mediaB(b, audioB, cameraB);
        for (auto *call : {&a, &b}) {
            connect(call, &CallController::errorOccurred, this,
                    [](const QString &code, const QString &message) { qWarning() << code << message; });
        }
        const rtc::Configuration lan;
        QVERIFY(a.getPeerManager()->setConfiguration(lan));
        QVERIFY(b.getPeerManager()->setConfiguration(lan));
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
        const auto room = a.newRoomId();
        a.joinCall(room, "user1");
        QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
        for (int round = 0; round < 2; ++round) {
            audioAtA.clear();
            audioAtB.clear();
            b.joinCall(room, "user2");
            QTRY_VERIFY_WITH_TIMEOUT(
                a.getState() == CallController::Connected || a.getState() == CallController::Disconnected, 15000);
            QCOMPARE(a.getState(), CallController::Connected);
            QTRY_COMPARE_WITH_TIMEOUT(b.getState(), CallController::Connected, 15000);
            a.micToggleConfirmed(true);
            b.micToggleConfirmed(true);
            a.cameraToggleConfirmed(true);
            b.cameraToggleConfirmed(true);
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
            b.leaveCall();
            QTRY_COMPARE_WITH_TIMEOUT(a.getState(), CallController::JoinedRoom, 10000);
            QVERIFY(!mediaA.remoteVideo()->videoFrame().isValid());
            QVERIFY(!mediaB.remoteVideo()->videoFrame().isValid());
        }
        a.leaveCall();
    }
};

QTEST_GUILESS_MAIN(CallMediaTest)
#include "CallMediaTest.moc"
