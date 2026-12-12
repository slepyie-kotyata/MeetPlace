#include "media/IncomingAudioSession.h"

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
    if (!playback.start(device))
        return false;
    mailbox = std::make_unique<AudioFrameMailbox>();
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
    return true;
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
