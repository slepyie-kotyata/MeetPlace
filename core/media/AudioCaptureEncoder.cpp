#include "media/AudioCaptureEncoder.h"
#include "media/AudioManager.h"

#include <QThread>
#include <exception>

AudioCaptureEncoder::AudioCaptureEncoder(QObject *parent) : QObject(parent) {}

void AudioCaptureEncoder::setAudioManager(AudioManager *manager) {
    if (manager && manager->thread() != thread()) {
        emit errorOccurred(QStringLiteral("AudioManager must share the encoder thread"));
        return;
    }
    disconnect(pcmConnection);
    disconnect(inputConnection);
    disconnect(meterConnection);
    disconnect(destroyedConnection);
    reset();
    if (!manager)
        return;
    pcmConnection = connect(manager, &AudioManager::pcmAvailable, this, &AudioCaptureEncoder::processPcm);
    inputConnection = connect(manager, &AudioManager::selectedInputChanged, this, &AudioCaptureEncoder::reset);
    meterConnection = connect(manager, &AudioManager::captureStopped, this, &AudioCaptureEncoder::reset);
    destroyedConnection = connect(manager, &QObject::destroyed, this, &AudioCaptureEncoder::reset);
}

void AudioCaptureEncoder::reset() {
    ++generation;
    converter.reset();
    encoder.reset();
    activeFormat = {};
}

void AudioCaptureEncoder::processPcm(const QByteArray &pcm, const QAudioFormat &format) {
    if (pcm.isEmpty())
        return;
    try {
        if (!converter || activeFormat != format) {
            reset();
            converter = std::make_unique<PcmConverter>(format);
            encoder = std::make_unique<OpusFrameEncoder>();
            activeFormat = format;
        }
        const auto samples = converter->convert(
            {reinterpret_cast<const std::byte *>(pcm.constData()), static_cast<std::size_t>(pcm.size())});
        const auto frames = encoder->push(samples);
        const auto currentGeneration = generation;
        for (const auto &frame : frames) {
            const auto timestamp = nextTimestamp;
            nextTimestamp += OpusCodec::FrameSamples;
            emit packetReady(QByteArray(reinterpret_cast<const char *>(frame.packet.data()),
                                        static_cast<qsizetype>(frame.packet.size())),
                             timestamp);
            // обработчик packetReady мог остановить захват или сменить микрофон
            if (generation != currentGeneration)
                break;
        }
    } catch (const std::exception &error) {
        reset();
        emit errorOccurred(QString::fromUtf8(error.what()));
    }
}
