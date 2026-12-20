#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQml/qqml.h>

#include "auth/AuthClient.h"
#include "call/CallController.h"
#include "media/AudioManager.h"
#include "media/CallMedia.h"
#include "media/LocalCameraManager.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Enjine"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("enjine.ru"));
    QCoreApplication::setApplicationName(QStringLiteral("MeetPlace"));

    LocalCameraManager cameraManager;
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "LocalCameraManager", &cameraManager);
    AudioManager audioManager;
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "AudioManager", &audioManager);
    const auto signaling =
        qEnvironmentVariable("MEETPLACE_SIGNALING_URL", QStringLiteral("wss://meetplace.enjine.ru/ws"));
    AuthClient::Configuration authConfig;
    authConfig.baseUrl = QUrl(QStringLiteral("https://meetplace.enjine.ru"));
    AuthClient auth(authConfig);
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "Auth", &auth);
    CallController call{QUrl(signaling), &auth};
    rtc::Configuration ice;
    ice.iceServers.emplace_back("stun:stun.l.google.com:19302");
    const auto turn = qgetenv("MEETPLACE_TURN_URL");
    try {
        if (!turn.isEmpty()) {
            rtc::IceServer server(turn.toStdString());
            if (server.type != rtc::IceServer::Type::Turn)
                throw std::invalid_argument("Expected a TURN URL");
            server.username = qgetenv("MEETPLACE_TURN_USERNAME").toStdString();
            server.password = qgetenv("MEETPLACE_TURN_PASSWORD").toStdString();
            ice.iceServers.push_back(std::move(server));
        }
        if (qEnvironmentVariableIntValue("MEETPLACE_RELAY_ONLY") == 1)
            ice.iceTransportPolicy = rtc::TransportPolicy::Relay;
        if (!call.getPeerManager()->setConfiguration(ice))
            throw std::invalid_argument("Missing TURN server");
    } catch (const std::exception &) {
        qCritical("Invalid MeetPlace ICE configuration; check TURN URL and relay-only settings");
        return 1;
    }
    CallMedia media(call, audioManager, cameraManager);
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "Call", &call);
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "CallMedia", &media);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("MeetPlace", "Main");

    return QGuiApplication::exec();
}
