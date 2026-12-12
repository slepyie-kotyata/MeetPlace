#include "media/AudioFrameMailbox.h"

#include <mutex>

struct AudioFrameMailbox::State {
    std::mutex mutex;
    AudioFrameMailbox *target = nullptr;
    qsizetype queuedBytes = 0;
};

AudioFrameMailbox::AudioFrameMailbox(QObject *parent) : QObject(parent), state(std::make_shared<State>()) {
    state->target = this;
}

AudioFrameMailbox::~AudioFrameMailbox() {
    close();
}

AudioFrameMailbox::Handle AudioFrameMailbox::handle() const {
    return state;
}

AudioFrameMailbox::PostResult AudioFrameMailbox::post(const Handle &handle, QByteArray pcm, quint32 timestamp) {
    constexpr qsizetype MaxQueuedBytes = 48000 * 2 / 2; // 500 ms of 48 kHz mono PCM16
    if (!handle || pcm.isEmpty() || pcm.size() > MaxQueuedBytes)
        return PostResult::Invalid;
    std::lock_guard lock(handle->mutex);
    if (!handle->target)
        return PostResult::Closed;
    if (handle->queuedBytes > MaxQueuedBytes - pcm.size())
        return PostResult::Full;
    const auto size = pcm.size();
    handle->queuedBytes += size;
    // Holding the mutex prevents destruction while Qt registers the event.
    const bool queued = QMetaObject::invokeMethod(
        handle->target,
        [handle, pcm = std::move(pcm), timestamp, size] {
            AudioFrameMailbox *target;
            {
                std::lock_guard guard(handle->mutex);
                handle->queuedBytes -= size;
                target = handle->target;
            }
            // This callback and destruction both run in the mailbox's Qt thread.
            if (target)
                emit target->frameReady(pcm, timestamp);
        },
        Qt::QueuedConnection);
    if (!queued)
        handle->queuedBytes -= size;
    return queued ? PostResult::Queued : PostResult::Error;
}

void AudioFrameMailbox::close() {
    std::lock_guard lock(state->mutex);
    state->target = nullptr;
}
