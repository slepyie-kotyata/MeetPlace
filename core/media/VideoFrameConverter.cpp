#include "media/VideoFrameConverter.h"

#include <QImage>
#include <QVideoFrameFormat>
#include <algorithm>
#include <stdexcept>

namespace {
std::uint8_t clamp(int value) {
    return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
}
} // namespace

I420Frame videoFrameToI420(const QVideoFrame &frame) {
    if (!frame.isValid() || frame.width() < 16 || frame.height() < 16 || frame.width() > 4096 ||
        frame.height() > 4096 || frame.width() % 2 || frame.height() % 2)
        throw std::invalid_argument("Unsupported video frame dimensions");
    const auto image = frame.toImage().convertToFormat(QImage::Format_RGBA8888);
    if (image.isNull() || image.width() != frame.width() || image.height() != frame.height())
        throw std::runtime_error("Cannot convert video frame to image");
    const int width = image.width(), height = image.height(), ySize = width * height;
    I420Frame output{width, height, std::vector<std::uint8_t>(ySize * 3 / 2)};
    // одна пара U и V на блок 2х2
    for (int y = 0; y < height; y += 2) {
        for (int x = 0; x < width; x += 2) {
            int sumR = 0, sumG = 0, sumB = 0;
            for (int dy = 0; dy < 2; ++dy) {
                const auto *row = image.constScanLine(y + dy);
                for (int dx = 0; dx < 2; ++dx) {
                    const auto *pixel = row + (x + dx) * 4;
                    const int r = pixel[0], g = pixel[1], b = pixel[2];
                    output.pixels[(y + dy) * width + x + dx] = clamp(((66 * r + 129 * g + 25 * b + 128) >> 8) + 16);
                    sumR += r;
                    sumG += g;
                    sumB += b;
                }
            }
            const int r = (sumR + 2) / 4, g = (sumG + 2) / 4, b = (sumB + 2) / 4;
            const int pos = (y / 2) * (width / 2) + x / 2;
            output.pixels[ySize + pos] = clamp(((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128);
            output.pixels[ySize + ySize / 4 + pos] = clamp(((112 * r - 94 * g - 18 * b + 128) >> 8) + 128);
        }
    }
    return output;
}

QVideoFrame i420ToVideoFrame(const I420Frame &frame) {
    if (frame.width < 16 || frame.height < 16 || frame.width > 4096 || frame.height > 4096 || frame.width % 2 ||
        frame.height % 2 || frame.pixels.size() != static_cast<std::size_t>(frame.width * frame.height * 3 / 2))
        throw std::invalid_argument("Invalid I420 frame");
    QVideoFrameFormat format(QSize(frame.width, frame.height), QVideoFrameFormat::Format_YUV420P);
    format.setColorSpace(QVideoFrameFormat::ColorSpace_BT601);
    format.setColorRange(QVideoFrameFormat::ColorRange_Video);
    QVideoFrame result(format);
    if (!result.map(QVideoFrame::WriteOnly))
        throw std::runtime_error("Cannot map output video frame");
    const int ySize = frame.width * frame.height;
    // у Qt в конце строки могут быть лишние байты
    for (int plane = 0; plane < 3; ++plane) {
        const int width = plane ? frame.width / 2 : frame.width;
        const int height = plane ? frame.height / 2 : frame.height;
        const int offset = plane ? ySize + (plane - 1) * ySize / 4 : 0;
        for (int row = 0; row < height; ++row)
            std::copy_n(frame.pixels.data() + offset + row * width, width,
                        result.bits(plane) + row * result.bytesPerLine(plane));
    }
    result.unmap();
    return result;
}
