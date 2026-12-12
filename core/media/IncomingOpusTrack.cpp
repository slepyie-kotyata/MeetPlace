#include "media/IncomingOpusTrack.h"
#include "media/OpusReceiveDecoder.h"

#include <atomic>
#include <rtc/track.hpp>

struct IncomingOpusTrack::State {
    OpusReceiveDecoder decoder;
    AudioFrameMailbox::Handle mailbox;
    std::atomic_bool closed{false};
    std::atomic_bool failed{false};
    std::atomic_uint64_t dropped{0};
    std::optional<quint32> expectedTimestamp;
};

IncomingOpusTrack::IncomingOpusTrack(std::shared_ptr<rtc::Track> input, AudioFrameMailbox::Handle mailbox)
    : state(std::make_shared<State>()), track(std::move(input)) {
    state->mailbox = std::move(mailbox);
    if (!track || !state->mailbox) {
        state->failed = true;
        return;
    }
    track->onFrame([shared = state](rtc::binary bytes, rtc::FrameInfo info) {
        if (shared->closed)
            return;
        // libdatachannel serializes a track's frame callback. Drop late/duplicate
        // packets before they can advance the stateful decoder out of order.
        if (shared->expectedTimestamp && static_cast<qint32>(info.timestamp - *shared->expectedTimestamp) < 0)
            return;
        try {
            const auto *data = reinterpret_cast<const std::uint8_t *>(bytes.data());
            const auto decoded = shared->decoder.decode({data, bytes.size()});
            if (!decoded || shared->closed)
                return;
            shared->expectedTimestamp = info.timestamp + static_cast<quint32>(decoded->size());
            const QByteArray pcm(reinterpret_cast<const char *>(decoded->data()),
                                 static_cast<qsizetype>(decoded->size() * sizeof(std::int16_t)));
            const auto result = AudioFrameMailbox::post(shared->mailbox, pcm, info.timestamp);
            if (result == AudioFrameMailbox::PostResult::Full)
                ++shared->dropped;
            if ((result == AudioFrameMailbox::PostResult::Error || result == AudioFrameMailbox::PostResult::Invalid) &&
                !shared->closed)
                shared->failed = true;
        } catch (const std::exception &) {
            shared->failed = true;
        }
    });
}

IncomingOpusTrack::~IncomingOpusTrack() {
    close();
}

void IncomingOpusTrack::close() {
    state->closed = true;
    if (track)
        track->onFrame(nullptr);
    state->decoder.close();
    track.reset();
}

bool IncomingOpusTrack::failed() const {
    return state->failed;
}

std::uint64_t IncomingOpusTrack::droppedFrames() const {
    return state->dropped;
}
