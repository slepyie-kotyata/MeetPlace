#include "media/OpusFrameEncoder.h"

#include <algorithm>
#include <stdexcept>

std::vector<EncodedAudioFrame> OpusFrameEncoder::push(std::span<const std::int16_t> samples) {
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
            frames.push_back({timestamp, codec.encode(pending)});
            timestamp += pending.size();
        }
    }
    return frames;
}
