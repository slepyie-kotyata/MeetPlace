#pragma once

#include "media/OpusCodec.h"

#include <mutex>
#include <optional>

class OpusReceiveDecoder {
  public:
    std::optional<std::vector<std::int16_t>> decode(std::span<const std::uint8_t> packet);
    void close();

  private:
    std::mutex mutex; // чтобы close не закрыл кодек посреди decode
    std::optional<OpusCodec> codec{std::in_place};
};
