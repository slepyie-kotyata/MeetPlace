#include "media/AudioPlayback.h"
#include "media/AudioFrameMailbox.h"

#include <QAudioFormat>
#include <QAudioSink>
#include <QIODevice>
#include <algorithm>
#include <cmath>

AudioPlayback::AudioPlayback(QObject *parent) : QObject(parent) {}
AudioPlayback::~AudioPlayback() = default;

bool AudioPlayback::start(const QAudioDevice &device) {
    stop();
    QAudioFormat format;
    format.setSampleRate(48000);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (device.isNull() || !device.isFormatSupported(format)) {
        emit errorOccurred(QStringLiteral("Audio output does not support 48 kHz mono PCM16"));
        return false;
    }
    sink = std::make_unique<QAudioSink>(device, format);
    sink->setBufferSize(48000 * 2 / 5); // target 200 ms
    sink->setVolume(volume);
    output = sink->start();
    if (!output || sink->error() != QAudio::NoError) {
        stop();
        emit errorOccurred(QStringLiteral("Cannot start audio output"));
        return false;
    }
    return true;
}

void AudioPlayback::stop() {
    if (sink)
        sink->stop();
    output = nullptr;
    sink.reset();
}

bool AudioPlayback::active() const {
    return sink && output && sink->error() == QAudio::NoError;
}

bool AudioPlayback::setMailbox(AudioFrameMailbox *mailbox) {
    if (mailbox && mailbox->thread() != thread()) {
        emit errorOccurred(QStringLiteral("Audio mailbox must share the playback thread"));
        return false;
    }
    disconnect(mailboxConnection);
    if (mailbox)
        mailboxConnection = connect(mailbox, &AudioFrameMailbox::frameReady, this, &AudioPlayback::play);
    return true;
}

void AudioPlayback::play(const QByteArray &pcm, quint32 timestamp) {
    Q_UNUSED(timestamp);
    if (pcm.isEmpty())
        return;
    if (!active() || pcm.size() % 2 != 0 || sink->bytesFree() < pcm.size()) {
        emit audioDropped(pcm.size());
        return;
    }
    const auto written = output->write(pcm);
    if (written != pcm.size())
        emit audioDropped(pcm.size() - std::max<qint64>(written, 0));
}

void AudioPlayback::setVolume(float newVolume) {
    if (!std::isfinite(newVolume))
        return;
    volume = std::clamp(newVolume, 0.0f, 1.0f);
    if (sink)
        sink->setVolume(volume);
}
