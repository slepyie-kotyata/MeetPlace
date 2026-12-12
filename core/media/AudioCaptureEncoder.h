#pragma once

#include "media/OpusFrameEncoder.h"
#include "media/PcmConverter.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QObject>
#include <memory>

class AudioManager;

// Synchronous capture-side adapter. All methods must run in its Qt thread.
// Reset codec/conversion state when the source stops or changes, even if the
// next format is identical. The sample clock survives reset for this object's
// lifetime; it does not account for time spent with capture stopped.
class AudioCaptureEncoder : public QObject {
    Q_OBJECT
  public:
    explicit AudioCaptureEncoder(QObject *parent = nullptr);
    // The manager and encoder must share a Qt thread. Passing nullptr detaches.
    void setAudioManager(AudioManager *manager);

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
    quint64 nextTimestamp = 0;
    QMetaObject::Connection pcmConnection, inputConnection, meterConnection, destroyedConnection;
};
