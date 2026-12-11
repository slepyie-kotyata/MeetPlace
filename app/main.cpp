#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <QtQml/qqml.h>

#include "media/AudioManager.h"
#include "media/LocalCameraManager.h"

int main(int argc, char *argv[])
{
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));

    QGuiApplication app(argc, argv);

    LocalCameraManager cameraManager;
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "LocalCameraManager", &cameraManager);
    AudioManager audioManager;
    qmlRegisterSingletonInstance("MeetPlace.Core", 1, 0, "AudioManager", &audioManager);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("MeetPlace", "Main");

    return QGuiApplication::exec();
}
