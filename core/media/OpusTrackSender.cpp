#include "media/OpusTrackSender.h"

#include <rtc/track.hpp>
#include <stdexcept>

OpusTrackSender::OpusTrackSender(std::shared_ptr<rtc::Track> track, std::uint32_t timestampBase)
    : track(std::move(track)), timestampBase(timestampBase) {}

bool OpusTrackSender::send(const QByteArray &packet, std::uint64_t timestamp) {
    if (packet.isEmpty() || packet.size() > 1275)
        return false;
    const auto current = track.lock();
    if (!current || !current->isOpen())
        return false;
    try {
        current->sendFrame(reinterpret_cast<const std::byte *>(packet.constData()),
                           static_cast<std::size_t>(packet.size()),
                           rtc::FrameInfo(timestampBase + static_cast<std::uint32_t>(timestamp)));
        return true;
    } catch (const std::exception &) {
        return false;
    }
}
