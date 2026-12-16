#include "media/OpusReceiveDecoder.h"

std::optional<std::vector<std::int16_t>> OpusReceiveDecoder::decode(std::span<const std::uint8_t> packet) {
    std::lock_guard lock(mutex);
    if (!codec)
        return std::nullopt;
    return codec->decode(packet);
}

void OpusReceiveDecoder::close() {
    std::lock_guard lock(mutex);
    codec.reset();
}
