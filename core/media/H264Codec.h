#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

struct I420Frame {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels; // tightly packed Y, U, V planes
};

// One instance per stream, accessed from one thread. Annex B access units.
class H264Codec {
  public:
    H264Codec(int width, int height, int fps = 30, int bitrate = 500000);
    ~H264Codec();
    H264Codec(const H264Codec &) = delete;
    H264Codec &operator=(const H264Codec &) = delete;

    std::vector<std::uint8_t> encode(std::span<const std::uint8_t> i420);
    I420Frame decode(std::span<const std::uint8_t> accessUnit);
    void requestKeyframe();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
