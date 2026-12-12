#pragma once

#include "media/OpusCodec.h"

#include <mutex>
#include <optional>

// Thread-safe decode/close boundary. The owner must keep this object alive
// while calling it; callbacks should capture a shared_ptr to it.
class OpusReceiveDecoder {
  public:
    std::optional<std::vector<std::int16_t>> decode(std::span<const std::uint8_t> packet);
    void close();

  private:
    std::mutex mutex;
    std::optional<OpusCodec> codec{std::in_place};
};
