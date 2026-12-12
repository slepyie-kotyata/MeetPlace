#include "media/OpusCodec.h"

#include <opus.h>
#include <stdexcept>
#include <string>

namespace {
void checkOpus(int result) {
    if (result < 0)
        throw std::runtime_error(std::string("Opus: ") + opus_strerror(result));
}
} // namespace

OpusCodec::OpusCodec() : encoder(nullptr, opus_encoder_destroy), decoder(nullptr, opus_decoder_destroy) {
    int error = OPUS_OK;
    encoder.reset(opus_encoder_create(SampleRate, 1, OPUS_APPLICATION_VOIP, &error));
    checkOpus(error);
    decoder.reset(opus_decoder_create(SampleRate, 1, &error));
    checkOpus(error);
}

OpusCodec::~OpusCodec() = default;

std::vector<std::uint8_t> OpusCodec::encode(std::span<const std::int16_t> samples) {
    if (samples.size() != FrameSamples)
        throw std::invalid_argument("Opus expects 960 mono samples");
    std::vector<std::uint8_t> packet(1275);
    const int size = opus_encode(encoder.get(), samples.data(), FrameSamples, packet.data(), int(packet.size()));
    checkOpus(size);
    packet.resize(size);
    return packet;
}

std::vector<std::int16_t> OpusCodec::decode(std::span<const std::uint8_t> packet) {
    if (packet.empty() || packet.size() > 1275)
        throw std::invalid_argument("Invalid Opus packet size");
    std::vector<std::int16_t> samples(SampleRate * 120 / 1000);
    const int size =
        opus_decode(decoder.get(), packet.data(), int(packet.size()), samples.data(), int(samples.size()), 0);
    checkOpus(size);
    samples.resize(size);
    return samples;
}
