#pragma once

#include <QAudioDevice>
#include <QByteArray>
#include <QObject>
#include <memory>

class QAudioSink;
class QIODevice;

// Qt-thread-only playback prototype for 48 kHz mono PCM16.
class AudioPlayback : public QObject {
    Q_OBJECT
  public:
    explicit AudioPlayback(QObject *parent = nullptr);
    ~AudioPlayback() override;
    bool start(const QAudioDevice &device);
    void stop();
    bool active() const;

  public slots:
    void play(const QByteArray &pcm, quint32 timestamp);
    void setVolume(float volume);

  signals:
    void errorOccurred(const QString &message);
    void audioDropped(qsizetype bytes);

  private:
    std::unique_ptr<QAudioSink> sink;
    QIODevice *output = nullptr;
    float volume = 1.0f;
};
