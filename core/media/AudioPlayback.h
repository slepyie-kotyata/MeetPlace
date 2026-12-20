#pragma once

#include <QAudioDevice>
#include <QByteArray>
#include <QObject>
#include <QTimer>
#include <memory>
#include <optional>

class QAudioSink;
class QIODevice;
class AudioFrameMailbox;

class AudioPlayback : public QObject {
    Q_OBJECT
  public:
    explicit AudioPlayback(QObject *parent = nullptr);
    ~AudioPlayback() override;
    bool start(const QAudioDevice &device);
    void stop();
    bool active() const;
    bool setMailbox(AudioFrameMailbox *mailbox);

  public slots:
    void play(const QByteArray &pcm, quint32 timestamp);
    void setVolume(float volume);

  signals:
    void errorOccurred(const QString &message);
    void audioDropped(qsizetype bytes);

  private:
    void writePending();
    std::unique_ptr<QAudioSink> sink;
    QIODevice *output = nullptr;
    float volume = 1.0f;
    QMetaObject::Connection mailboxConnection;
    QTimer writer;
    QByteArray pending;
    std::optional<quint32> expectedTimestamp;
    int channels = 1;
};
