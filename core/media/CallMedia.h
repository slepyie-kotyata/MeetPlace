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

  public:
    CallMedia(CallController &controller, AudioManager &audio, LocalCameraManager &camera);
    ~CallMedia() override;
    QVideoSink *localVideo();
    QVideoSink *remoteVideo();
    Q_INVOKABLE void attachVideoOutput(bool local, QVideoSink *output);

  signals:
    void audioFrameDecoded(const QString &peerId, quint32 timestamp);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
