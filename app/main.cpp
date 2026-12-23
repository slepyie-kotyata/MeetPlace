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
