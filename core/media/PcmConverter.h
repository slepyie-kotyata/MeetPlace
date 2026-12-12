#pragma once

#include <QAudioFormat>
#include <QByteArray>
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
    std::uint64_t phase = 0;
};
