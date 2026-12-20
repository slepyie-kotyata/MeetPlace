#pragma once

#include <QObject>
#include <QVideoSink>
#include <memory>

class AudioManager;
class CallController;
class LocalCameraManager;

// Lives on the controller thread. The controller and device managers outlive it.
class CallMedia : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool localVideoAvailable READ localVideoAvailable NOTIFY localVideoAvailableChanged)
    Q_PROPERTY(bool remoteVideoAvailable READ remoteVideoAvailable NOTIFY remoteVideoAvailableChanged)

  public:
    CallMedia(CallController &controller, AudioManager &audio, LocalCameraManager &camera);
    ~CallMedia() override;
    QVideoSink *localVideo();
    QVideoSink *remoteVideo();
    bool localVideoAvailable() const;
    bool remoteVideoAvailable() const;
    Q_INVOKABLE void attachVideoOutput(bool local, QVideoSink *output);
    Q_INVOKABLE void attachRemoteVideoOutput(const QString &peerId, QVideoSink *output);
    Q_INVOKABLE void detachRemoteVideoOutput(const QString &peerId, QVideoSink *output);
    Q_INVOKABLE bool remoteVideoAvailableForPeer(const QString &peerId) const;

  signals:
    void localVideoAvailableChanged();
    void remoteVideoAvailableChanged();
    void remotePeerVideoAvailableChanged(const QString &peerId, bool available);
    void audioFrameDecoded(const QString &peerId, quint32 timestamp);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
