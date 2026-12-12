#pragma once

#include <QAudioFormat>
#include <QByteArray>
#include <array>
#include <span>
#include <vector>

// Streaming PCM-to-48 kHz mono converter for the codec PoC. Not thread-safe.
class PcmConverter {
  public:
    explicit PcmConverter(const QAudioFormat &format);
    std::vector<std::int16_t> convert(std::span<const std::byte> bytes);

  private:
    QAudioFormat format;
    QByteArray remainder;
    std::vector<float> samples;
    static constexpr int FilterTaps = 41;
    std::array<float, FilterTaps> filter{}, history{};
    int filterCursor = 0;
    std::uint64_t phase = 0;
};
