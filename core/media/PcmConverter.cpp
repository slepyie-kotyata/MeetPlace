#include "media/PcmConverter.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <stdexcept>

namespace {
template <typename T> T readSample(const char *p) {
    T result;
    std::memcpy(&result, p, sizeof(T));
    return result;
}

float sampleValue(const char *p, QAudioFormat::SampleFormat format) {
    switch (format) {
    case QAudioFormat::UInt8:
        return (readSample<std::uint8_t>(p) - 128) / 128.0f;
    case QAudioFormat::Int16:
        return readSample<std::int16_t>(p) / 32768.0f;
    case QAudioFormat::Int32:
        return static_cast<float>(readSample<std::int32_t>(p) / 2147483648.0);
    case QAudioFormat::Float: {
        const auto value = readSample<float>(p);
        return std::isfinite(value) ? std::clamp(value, -1.0f, 1.0f) : 0.0f;
    }
    default:
        throw std::invalid_argument("Unsupported PCM sample format");
    }
}
} // namespace

PcmConverter::PcmConverter(const QAudioFormat &format) : format(format) {
    if (!format.isValid() || format.sampleRate() < 8000 || format.sampleRate() > 192000 || format.channelCount() < 1 ||
        format.channelCount() > 8 || format.bytesPerSample() == 0 ||
        (format.sampleFormat() != QAudioFormat::UInt8 && format.sampleFormat() != QAudioFormat::Int16 &&
         format.sampleFormat() != QAudioFormat::Int32 && format.sampleFormat() != QAudioFormat::Float))
        throw std::invalid_argument("Unsupported PCM format");
    if (format.sampleRate() > 48000) {
        // A streaming windowed-sinc low pass before downsampling. Leave a
        // transition band below 24 kHz to suppress out-of-band aliases.
        const double cutoff = 20000.0 / format.sampleRate();
        double sum = 0;
        for (int tap = 0; tap < FilterTaps; ++tap) {
            const int offset = tap - FilterTaps / 2;
            const double angle = std::numbers::pi * offset;
            const double sinc = offset ? std::sin(2 * cutoff * angle) / angle : 2 * cutoff;
            filter[tap] = static_cast<float>(sinc * (0.5 + 0.5 * std::cos(angle / (FilterTaps / 2))));
            sum += filter[tap];
        }
        for (auto &coefficient : filter)
            coefficient = static_cast<float>(coefficient / sum);
    }
}

std::vector<std::int16_t> PcmConverter::convert(std::span<const std::byte> bytes) {
    if (bytes.size() > 1024 * 1024)
        throw std::invalid_argument("PCM input chunk is too large");
    remainder.append(reinterpret_cast<const char *>(bytes.data()), static_cast<qsizetype>(bytes.size()));
    const int frameBytes = format.bytesPerFrame();
    const qsizetype count = remainder.size() / frameBytes;
    samples.reserve(samples.size() + static_cast<std::size_t>(count));
    for (qsizetype i = 0; i < count; ++i) {
        float sum = 0;
        for (int channel = 0; channel < format.channelCount(); ++channel)
            sum += sampleValue(remainder.constData() + i * frameBytes + channel * format.bytesPerSample(),
                               format.sampleFormat());
        float mono = sum / format.channelCount();
        if (format.sampleRate() > 48000) {
            history[filterCursor] = mono;
            mono = 0;
            for (int tap = 0; tap < FilterTaps; ++tap)
                mono += filter[tap] * history[(filterCursor + FilterTaps - tap) % FilterTaps];
            filterCursor = (filterCursor + 1) % FilterTaps;
        }
        samples.push_back(mono);
    }
    remainder.remove(0, count * frameBytes);

    constexpr std::uint64_t outputRate = 48000;
    std::vector<std::int16_t> output;
    while (phase / outputRate + 1 < samples.size()) {
        const auto index = static_cast<std::size_t>(phase / outputRate);
        const float fraction = float(phase % outputRate) / outputRate;
        const float value = samples[index] + (samples[index + 1] - samples[index]) * fraction;
        output.push_back(static_cast<std::int16_t>(std::clamp(std::lround(value * 32768.0f), -32768L, 32767L)));
        phase += static_cast<std::uint64_t>(format.sampleRate());
    }
    if (!samples.empty()) {
        const auto consumed = std::min(static_cast<std::size_t>(phase / outputRate), samples.size() - 1);
        samples.erase(samples.begin(), samples.begin() + static_cast<std::ptrdiff_t>(consumed));
        phase -= consumed * outputRate;
    }
    return output;
}
