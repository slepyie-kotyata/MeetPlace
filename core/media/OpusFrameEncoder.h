#pragma once

#include "media/OpusCodec.h"

#include <array>

struct EncodedAudioFrame {
    std::uint64_t timestamp; // метка первого отсчёта кадра
    std::vector<std::uint8_t> packet;
};

class OpusFrameEncoder {
  public:
    std::vector<EncodedAudioFrame> push(std::span<const std::int16_t> samples);

  private:
    OpusCodec codec;
    std::array<std::int16_t, OpusCodec::FrameSamples> pending{};
    std::size_t pendingSamples = 0;
    std::uint64_t timestamp = 0;
};
