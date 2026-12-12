#pragma once

#include "media/AudioFrameMailbox.h"
#include "media/AudioPlayback.h"
#include "media/IncomingOpusTrack.h"

// One remote audio stream. All public methods run in the owning Qt thread.
// The track must have an Opus depacketizer configured by the caller.
class IncomingAudioSession : public QObject {
    Q_OBJECT
  public:
    explicit IncomingAudioSession(QObject *parent = nullptr);
    ~IncomingAudioSession() override;
    bool start(const std::shared_ptr<rtc::Track> &track, const QAudioDevice &device);
    void stop();
    bool active() const;
    bool setOutputDevice(const QAudioDevice &device);

  public slots:
    void setVolume(float volume);

  signals:
    void errorOccurred(const QString &message);
    void audioDropped(qsizetype bytes);
    void frameDecoded(quint32 timestamp);

  private:
    AudioPlayback playback;
    std::unique_ptr<AudioFrameMailbox> mailbox;
    std::unique_ptr<IncomingOpusTrack> incoming;
};
