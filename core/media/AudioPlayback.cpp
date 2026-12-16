#include "media/AudioPlayback.h"
#include "media/AudioFrameMailbox.h"

#include <QAudioFormat>
#include <QAudioSink>
#include <QIODevice>
#include <algorithm>
#include <cmath>
#include <cstring>

AudioPlayback::AudioPlayback(QObject *parent) : QObject(parent) {
    writer.setInterval(10);
    connect(&writer, &QTimer::timeout, this, &AudioPlayback::writePending);
}
AudioPlayback::~AudioPlayback() = default;

bool AudioPlayback::start(const QAudioDevice &device) {
    stop();
    QAudioFormat format;
    format.setSampleRate(48000);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(format))
        format.setChannelCount(2);
    if (device.isNull() || !device.isFormatSupported(format)) {
        emit errorOccurred(QStringLiteral("Динамик не поддерживает PCM16 48 кГц (моно или стерео)"));
        return false;
    }
    channels = format.channelCount();
    sink = std::make_unique<QAudioSink>(device, format);
    sink->setBufferSize(format.bytesForDuration(80000));
    sink->setVolume(volume);
    connect(sink.get(), &QAudioSink::stateChanged, this, [this](QAudio::State state) {
        if (state == QAudio::StoppedState && sink && sink->error() != QAudio::NoError)
            emit errorOccurred(QStringLiteral("Воспроизведение звука остановилось"));
    });
    output = sink->start();
    if (!output || sink->error() != QAudio::NoError) {
        stop();
        emit errorOccurred(QStringLiteral("Cannot start audio output"));
        return false;
    }
    return true;
}

void AudioPlayback::stop() {
    writer.stop();
    pending.clear();
    expectedTimestamp.reset();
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
    if (pcm.isEmpty())
        return;
    if (!active() || pcm.size() % 2 != 0) {
        emit audioDropped(pcm.size());
        return;
    }
    const auto gap = expectedTimestamp ? static_cast<qint32>(timestamp - *expectedTimestamp) : 0;
    if (gap < 0) {
        emit audioDropped(pcm.size());
        return;
    }
    expectedTimestamp = timestamp + static_cast<quint32>(pcm.size() / 2);
    // Fill short gaps; after longer interruptions resume directly at the live edge.
    if (gap > 0 && gap <= 1920)
        pending.append(gap * 2 * channels, '\0');
    if (channels == 1) {
        pending.append(pcm);
    } else {
        const auto offset = pending.size();
        pending.resize(offset + pcm.size() * 2);
        for (qsizetype i = 0; i < pcm.size(); i += 2) {
            std::memcpy(pending.data() + offset + i * 2, pcm.constData() + i, 2);
            std::memcpy(pending.data() + offset + i * 2 + 2, pcm.constData() + i, 2);
        }
    }
    if (const auto limit = sink->format().bytesForDuration(80000); pending.size() > limit) {
        const auto excess = pending.size() - limit;
        pending.chop(excess);
        emit audioDropped(excess / channels);
    }
    writePending();
    if (!pending.isEmpty() && !writer.isActive())
        writer.start();
}

void AudioPlayback::writePending() {
    if (!active() || pending.isEmpty()) {
        writer.stop();
        return;
    }
    const auto size = std::min<qsizetype>(sink->bytesFree(), pending.size());
    if (size <= 0)
        return;
    const auto written = output->write(pending.constData(), size);
    if (written > 0)
        pending.remove(0, written);
    if (written < 0) {
        pending.clear();
        writer.stop();
        emit errorOccurred(QStringLiteral("Не удалось записать звук в динамик"));
    }
}

void AudioPlayback::setVolume(float newVolume) {
    if (!std::isfinite(newVolume))
        return;
    volume = std::clamp(newVolume, 0.0f, 1.0f);
    if (sink)
        sink->setVolume(volume);
}
