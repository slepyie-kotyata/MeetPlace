#pragma once

#include "media/OpusFrameEncoder.h"
#include "media/PcmConverter.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QObject>
#include <QTimer>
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
    void setThreshold(float threshold);

  signals:
    void packetReady(const QByteArray &packet, quint64 timestamp); // метка в отсчётах 48 кГц
    void errorOccurred(const QString &message);
    void speakingChanged(bool speaking);

  private:
    QAudioFormat activeFormat;
    std::unique_ptr<PcmConverter> converter;
    std::unique_ptr<OpusFrameEncoder> encoder;
    quint64 generation = 0;
    quint64 nextTimestamp = 0;
    float threshold = 0.0f;
    bool speaking = false;
    QTimer activityTimeout;
    void setSpeaking(bool active);
    QMetaObject::Connection pcmConnection, inputConnection, meterConnection, destroyedConnection;
};
