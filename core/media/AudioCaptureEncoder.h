#pragma once

#include "media/OpusFrameEncoder.h"
#include "media/PcmConverter.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QObject>
#include <memory>

class AudioManager;

class AudioCaptureEncoder : public QObject {
    Q_OBJECT
  public:
    explicit AudioCaptureEncoder(QObject *parent = nullptr);
    void setAudioManager(AudioManager *manager);

  public slots:
    void processPcm(const QByteArray &pcm, const QAudioFormat &format);
    void reset();

  signals:
    void packetReady(const QByteArray &packet, quint64 timestamp); // метка в отсчётах 48 кГц
    void errorOccurred(const QString &message);

  private:
    QAudioFormat activeFormat;
    std::unique_ptr<PcmConverter> converter;
    std::unique_ptr<OpusFrameEncoder> encoder;
    quint64 generation = 0;
    quint64 nextTimestamp = 0;
    QMetaObject::Connection pcmConnection, inputConnection, meterConnection, destroyedConnection;
};
