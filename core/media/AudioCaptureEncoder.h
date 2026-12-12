#pragma once

#include "media/OpusFrameEncoder.h"
#include "media/PcmConverter.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QObject>
#include <memory>

// Synchronous capture-side adapter. All methods must run in its Qt thread.
// Reset when the source stops or changes, even if the next format is identical.
class AudioCaptureEncoder : public QObject {
    Q_OBJECT
  public:
    explicit AudioCaptureEncoder(QObject *parent = nullptr);

  public slots:
    void processPcm(const QByteArray &pcm, const QAudioFormat &format);
    void reset();

  signals:
    void packetReady(const QByteArray &packet, quint64 timestamp);
    void errorOccurred(const QString &message);

  private:
    QAudioFormat activeFormat;
    std::unique_ptr<PcmConverter> converter;
    std::unique_ptr<OpusFrameEncoder> encoder;
    quint64 generation = 0;
};
