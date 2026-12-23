#pragma once

#include "media/OpusCodec.h"

#include <array>

struct EncodedAudioFrame {
    std::uint64_t timestamp; // метка первого отсчёта кадра
    std::vector<std::uint8_t> packet;
    bool speaking = false;
};

class OpusFrameEncoder {
  public:
    static constexpr int HoldMilliseconds = 250;
    static constexpr float DefaultActivityLevel = 0.02f;
    std::vector<EncodedAudioFrame> push(std::span<const std::int16_t> samples, float threshold = 0.0f);
    static float level(std::span<const std::int16_t> samples);

  private:
    OpusCodec codec;
    std::array<std::int16_t, OpusCodec::FrameSamples> pending{};
    std::size_t pendingSamples = 0;
    std::uint64_t timestamp = 0;
    std::uint64_t activeUntil = 0;
};
