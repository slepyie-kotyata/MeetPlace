#pragma once

#include <QByteArray>
#include <cstdint>
#include <memory>

namespace rtc {
class Track;
}

// Called in the owning media thread. The caller owns stream timestamp and
// track lifetime; RTP timestamps wrap naturally at 32 bits.
class OpusTrackSender {
  public:
    explicit OpusTrackSender(std::shared_ptr<rtc::Track> track, std::uint32_t timestampBase = 0);
    bool send(const QByteArray &packet, std::uint64_t timestamp);

  private:
    std::weak_ptr<rtc::Track> track;
    std::uint32_t timestampBase;
};
