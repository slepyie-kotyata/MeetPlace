#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

struct OpusEncoder;
struct OpusDecoder;

// One instance per stream; instances are stateful and not thread-safe.
class OpusCodec {
  public:
    static constexpr int SampleRate = 48000;
    static constexpr int FrameSamples = 960; // 20 ms, mono

    OpusCodec();
    ~OpusCodec();
    OpusCodec(const OpusCodec &) = delete;
    OpusCodec &operator=(const OpusCodec &) = delete;

    std::vector<std::uint8_t> encode(std::span<const std::int16_t> samples);
    std::vector<std::int16_t> decode(std::span<const std::uint8_t> packet);

  private:
    std::unique_ptr<OpusEncoder, void (*)(OpusEncoder *)> encoder;
    std::unique_ptr<OpusDecoder, void (*)(OpusDecoder *)> decoder;
};
