#pragma once

#include "media/AudioFrameMailbox.h"
#include <cstdint>
#include <memory>

namespace rtc {
class Track;
}

class IncomingOpusTrack {
  public:
    IncomingOpusTrack(std::shared_ptr<rtc::Track> track, AudioFrameMailbox::Handle mailbox);
    ~IncomingOpusTrack();
    IncomingOpusTrack(const IncomingOpusTrack &) = delete;
    IncomingOpusTrack &operator=(const IncomingOpusTrack &) = delete;
    void close();
    bool failed() const;
    std::uint64_t droppedFrames() const;

  private:
    struct State;
    std::shared_ptr<State> state;
    std::shared_ptr<rtc::Track> track;
};
