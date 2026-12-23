#include "media/IncomingAudioSession.h"
#include "media/OpusFrameEncoder.h"
#include <cstring>

IncomingAudioSession::IncomingAudioSession(QObject *parent) : QObject(parent) {
    connect(&playback, &AudioPlayback::errorOccurred, this, &IncomingAudioSession::errorOccurred);
    connect(&playback, &AudioPlayback::audioDropped, this, &IncomingAudioSession::audioDropped);
}

IncomingAudioSession::~IncomingAudioSession() {
    stop();
}

bool IncomingAudioSession::start(const std::shared_ptr<rtc::Track> &track, const QAudioDevice &device) {
    stop();
    if (!track) {
        emit errorOccurred(QStringLiteral("Missing incoming audio track"));
        return false;
    }
    mailbox = std::make_unique<AudioFrameMailbox>();
    connect(mailbox.get(), &AudioFrameMailbox::frameReady, this,
            [this](const QByteArray &pcm, quint32 timestamp) {
                std::vector<std::int16_t> samples(pcm.size() / sizeof(std::int16_t));
                std::memcpy(samples.data(), pcm.constData(), samples.size() * sizeof(std::int16_t));
                if (OpusFrameEncoder::level(samples) > OpusFrameEncoder::DefaultActivityLevel)
                    emit voiceDetected();
                emit frameDecoded(timestamp);
            });
    if (!playback.setMailbox(mailbox.get())) {
        stop();
        return false;
    }
    incoming = std::make_unique<IncomingOpusTrack>(track, mailbox->handle());
    if (incoming->failed()) {
        stop();
        emit errorOccurred(QStringLiteral("Cannot attach incoming audio track"));
        return false;
    }
    return setOutputDevice(device);
}

bool IncomingAudioSession::setOutputDevice(const QAudioDevice &device) {
    return playback.start(device);
}

void IncomingAudioSession::stop() {
    if (mailbox)
        mailbox->close();
    if (incoming)
        incoming->close();
    incoming.reset();
    playback.setMailbox(nullptr);
    mailbox.reset();
    playback.stop();
}

bool IncomingAudioSession::active() const {
    return incoming && !incoming->failed() && playback.active();
}

void IncomingAudioSession::setVolume(float volume) {
    playback.setVolume(volume);
}
