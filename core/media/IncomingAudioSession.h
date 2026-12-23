#pragma once

#include "media/AudioFrameMailbox.h"
#include "media/AudioPlayback.h"
#include "media/IncomingOpusTrack.h"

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
    void voiceDetected();

  private:
    AudioPlayback playback;
    std::unique_ptr<AudioFrameMailbox> mailbox;
    std::unique_ptr<IncomingOpusTrack> incoming;
};
