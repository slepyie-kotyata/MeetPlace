#include "LocalCameraManager.h"

#include <QDebug>
#include <QGuiApplication>
#include <QPermissions>
#include <QVideoFrame>

#include <algorithm>

LocalCameraManager::LocalCameraManager(QObject *parent)
    : QObject(parent), m_devices(new QMediaDevices(this)), m_session(new QMediaCaptureSession(this)),
      m_captureSink(new QVideoSink(this)) {
    refreshCameraList();

    // кадры для звонка нужны и без предпросмотра
    m_session->setVideoSink(m_captureSink);
    connect(m_captureSink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame &frame) {
        if (m_previewSink)
            m_previewSink->setVideoFrame(frame);
        if (frame.isValid()) {
            emit frameArrived(frame.width(), frame.height(), int(frame.pixelFormat()));
            emit videoFrameAvailable(frame);
        }
    });

    connect(m_devices, &QMediaDevices::videoInputsChanged, this, &LocalCameraManager::handleVideoInputsChanged);
}

LocalCameraManager::~LocalCameraManager() {
    closeCamera();
}

QVariantList LocalCameraManager::cameras() const {
    return m_cameras;
}

bool LocalCameraManager::active() const {
    return m_active;
}

QString LocalCameraManager::selectedCameraId() const {
    return m_lastDeviceId;
}

QVideoSink *LocalCameraManager::videoSink() const {
    return m_previewSink;
}

void LocalCameraManager::setVideoSink(QVideoSink *sink) {
    if (m_previewSink == sink)
        return;
    if (m_previewSink)
        disconnect(m_previewSink, &QObject::destroyed, this, nullptr);
    m_previewSink = sink;
    if (sink)
        connect(sink, &QObject::destroyed, this, [this] { emit videoSinkChanged(); });
    emit videoSinkChanged();
}

void LocalCameraManager::start(const QString &deviceId) {
    m_previewRequested = true;
    startCapture(deviceId);
}

void LocalCameraManager::startCapture(const QString &deviceId) {
    const auto generation = ++m_requestGeneration;
    QCameraPermission cameraPermission;

    switch (qGuiApp->checkPermission(cameraPermission)) {
    case Qt::PermissionStatus::Undetermined:
        qGuiApp->requestPermission(cameraPermission, this, [this, deviceId, generation] {
            if (generation == m_requestGeneration)
                startCapture(deviceId);
        });
        return;
    case Qt::PermissionStatus::Denied:
        qWarning() << "Camera permission denied — check System Settings → Privacy → Camera";
        emit mediaErrorOccurred(QStringLiteral("permission-denied"),
                                QStringLiteral("Нет доступа к камере (System Settings → Privacy → Camera)"));
        return;
    case Qt::PermissionStatus::Granted:
        break;
    }

    openCamera(deviceId);
}

bool LocalCameraManager::openCamera(const QString &deviceId) {
    const QCameraDevice device = findDevice(deviceId);
    if (device.isNull()) {
        qWarning() << "Camera not found:" << deviceId;
        emit mediaErrorOccurred(QStringLiteral("open-failed"), QStringLiteral("Камера не найдена: %1").arg(deviceId));
        return false;
    }

    if (m_camera && m_camera->cameraDevice() == device) {
        updateCallState();
        return true;
    }
    closeCamera();

    m_camera = new QCamera(device, this);
    m_session->setCamera(m_camera);
    connect(m_camera, &QCamera::activeChanged, this, [this](bool active) {
        if (m_active != active) {
            m_active = active;
            emit activeChanged();
        }
        updateCallState();
    });
    connect(m_camera, &QCamera::errorOccurred, this, [this](QCamera::Error error, const QString &errorString) {
        Q_UNUSED(error);
        closeCamera();
        emit mediaErrorOccurred(QStringLiteral("open-failed"), errorString);
    });
    m_lastDeviceId = QString::fromUtf8(device.id());
    emit selectedCameraChanged();
    qDebug() << "Camera started:" << device.description()
             << "default format:" << m_camera->cameraFormat().pixelFormat();
    m_camera->start();
    return true;
}

void LocalCameraManager::onCameraToggleRequested(bool enable) {
    m_callRequested = enable;
    if (enable) {
        if (m_camera)
            updateCallState();
        else
            startCapture(m_lastDeviceId);
    } else if (!m_previewRequested) {
        closeCamera();
    } else {
        updateCallState();
    }
}

void LocalCameraManager::updateCallState() {
    const bool capturing = m_active && m_callRequested;
    if (m_callCapturing != capturing) {
        m_callCapturing = capturing;
        emit cameraStateChanged(capturing);
    }
}

void LocalCameraManager::handleVideoInputsChanged() {
    refreshCameraList();

    if (!m_camera)
        return;
    const QString activeId = QString::fromUtf8(m_camera->cameraDevice().id());
    const auto inputs = m_devices->videoInputs();
    const bool lost = std::none_of(inputs.cbegin(), inputs.cend(), [&activeId](const QCameraDevice &d) {
        return QString::fromUtf8(d.id()) == activeId;
    });
    if (lost) {
        qWarning() << "Camera lost:" << activeId;
        closeCamera();
        m_lastDeviceId.clear();
        emit mediaErrorOccurred(QStringLiteral("device-lost"), QStringLiteral("Камера отключена: %1").arg(activeId));
        if (m_previewRequested || m_callRequested)
            startCapture({});
    }
}

void LocalCameraManager::stop() {
    m_previewRequested = false;
    if (!m_callRequested)
        closeCamera();
}

void LocalCameraManager::closeCamera() {
    ++m_requestGeneration;
    if (!m_camera)
        return;
    auto *camera = m_camera;
    m_camera = nullptr;
    disconnect(camera, nullptr, this, nullptr);
    camera->stop();
    m_session->setCamera(nullptr);
    camera->deleteLater();

    if (m_active) {
        m_active = false;
        emit activeChanged();
    }
    updateCallState();
}

void LocalCameraManager::refreshCameraList() {
    m_cameras.clear();
    const auto inputs = m_devices->videoInputs();
    m_cameras.reserve(inputs.size());
    for (const QCameraDevice &d : inputs) {
        m_cameras.append(QVariantMap{
            {"id", QString::fromUtf8(d.id())},
            {"name", d.description()},
        });
    }
    emit camerasChanged();
}

QCameraDevice LocalCameraManager::findDevice(const QString &deviceId) const {
    if (deviceId.isEmpty())
        return QMediaDevices::defaultVideoInput();

    const auto inputs = m_devices->videoInputs();
    for (const QCameraDevice &d : inputs) {
        if (d.id() == deviceId)
            return d;
    }
    return {};
}
