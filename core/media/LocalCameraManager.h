#ifndef LOCALCAMERAMANAGER_H
#define LOCALCAMERAMANAGER_H

#include <QCamera>
#include <QCameraDevice>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVideoSink>

class LocalCameraManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList cameras READ cameras NOTIFY camerasChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(QString selectedCameraId READ selectedCameraId NOTIFY selectedCameraChanged)
    Q_PROPERTY(QVideoSink *videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged)

  public:
    explicit LocalCameraManager(QObject *parent = nullptr);
    ~LocalCameraManager() override;

    QVariantList cameras() const;
    bool active() const;
    QString selectedCameraId() const;
    QVideoSink *videoSink() const;

    Q_INVOKABLE void start(const QString &deviceId = {});
    Q_INVOKABLE void stop();

  public slots:
    void setVideoSink(QVideoSink *sink);
    // хэндшейк с CallController:
    // CallController::cameraToggleRequested -> сюда,
    // LocalCameraManager::cameraStateChanged -> CallController::cameraToggleConfirmed
    void onCameraToggleRequested(bool enable);

  signals:
    void camerasChanged();
    void activeChanged();
    void selectedCameraChanged();
    void videoSinkChanged();
    void frameArrived(int width, int height, int pixelFormat);
    // Delivered in this object's thread; consumers must establish their own
    // ownership and thread policy before retaining or mapping the frame.
    void videoFrameAvailable(const QVideoFrame &frame);
    void cameraStateChanged(bool enabled);
    void mediaErrorOccurred(const QString &code, const QString &message);

  private slots:
    void handleVideoInputsChanged();

  private:
    void refreshCameraList();
    QCameraDevice findDevice(const QString &deviceId) const;
    bool openCamera(const QString &deviceId);
    void startCapture(const QString &deviceId);
    void closeCamera();
    void updateCallState();

    QMediaDevices *m_devices = nullptr;
    QCamera *m_camera = nullptr;
    QMediaCaptureSession *m_session = nullptr;
    QVideoSink *m_captureSink = nullptr;
    QPointer<QVideoSink> m_previewSink;
    QVariantList m_cameras;
    bool m_active = false;
    bool m_previewRequested = false;
    bool m_callRequested = false;
    bool m_callCapturing = false;
    QString m_lastDeviceId; // последняя успешно открытая камера (для toggle)
    unsigned int m_requestGeneration = 0;
};

#endif // LOCALCAMERAMANAGER_H
