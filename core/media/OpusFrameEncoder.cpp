#include "media/OpusFrameEncoder.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

float OpusFrameEncoder::level(std::span<const std::int16_t> samples) {
    if (samples.empty())
        return 0.0f;
    double sum = 0.0;
    for (const auto sample : samples) {
        const double normalized = sample / 32768.0;
        sum += normalized * normalized;
    }
    return static_cast<float>(std::sqrt(sum / samples.size()));
}

std::vector<EncodedAudioFrame> OpusFrameEncoder::push(std::span<const std::int16_t> samples, float threshold) {
    if (samples.size() > OpusCodec::SampleRate)
        throw std::invalid_argument("PCM chunk exceeds one second");
    std::vector<EncodedAudioFrame> frames;
    while (!samples.empty()) {
        const auto count = std::min(samples.size(), pending.size() - pendingSamples);
        std::copy_n(samples.begin(), count, pending.begin() + static_cast<std::ptrdiff_t>(pendingSamples));
        pendingSamples += count;
        samples = samples.subspan(count);
        if (pendingSamples == pending.size()) {
            pendingSamples = 0;
            if (level(pending) > (threshold > 0.0f ? threshold : DefaultActivityLevel))
                activeUntil = timestamp + pending.size() + OpusCodec::SampleRate * HoldMilliseconds / 1000;
            const bool speaking = timestamp < activeUntil;
            frames.push_back({timestamp, {}, speaking});
            // Пропущенные кадры продвигают RTP-время так же, как отправленные.
            if (threshold == 0.0f || speaking)
                frames.back().packet = codec.encode(pending);
            timestamp += pending.size();
        }
    }
    return frames;
}
