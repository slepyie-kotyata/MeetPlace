#include "media/H264Codec.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <wels/codec_api.h>

struct H264Codec::Impl {
    ISVCEncoder *encoder = nullptr;
    ISVCDecoder *decoder = nullptr;
    int width = 0;
    int height = 0;
    ~Impl() {
        if (encoder) {
            encoder->Uninitialize();
            WelsDestroySVCEncoder(encoder);
        }
        if (decoder) {
            decoder->Uninitialize();
            WelsDestroyDecoder(decoder);
        }
    }
};

H264Codec::H264Codec(int width, int height, int fps, int bitrate) : impl(std::make_unique<Impl>()) {
    if (width < 16 || height < 16 || width > 4096 || height > 4096 || width % 2 || height % 2 || fps < 1 || fps > 60 ||
        bitrate <= 0)
        throw std::invalid_argument("Invalid H264 encoder parameters");
    impl->width = width;
    impl->height = height;
    if (WelsCreateSVCEncoder(&impl->encoder) != 0 || !impl->encoder)
        throw std::runtime_error("Cannot create H264 encoder");
    SEncParamBase params{};
    params.iUsageType = CAMERA_VIDEO_REAL_TIME;
    params.iPicWidth = width;
    params.iPicHeight = height;
    params.iTargetBitrate = bitrate;
    params.iRCMode = RC_BITRATE_MODE;
    params.fMaxFrameRate = static_cast<float>(fps);
    if (impl->encoder->Initialize(&params) != 0)
        throw std::runtime_error("Cannot initialize H264 encoder");
    if (WelsCreateDecoder(&impl->decoder) != 0 || !impl->decoder)
        throw std::runtime_error("Cannot create H264 decoder");
    SDecodingParam decParams{};
    decParams.sVideoProperty.eVideoBsType = VIDEO_BITSTREAM_AVC;
    if (impl->decoder->Initialize(&decParams) != 0)
        throw std::runtime_error("Cannot initialize H264 decoder");
}

H264Codec::~H264Codec() = default;

std::vector<std::uint8_t> H264Codec::encode(std::span<const std::uint8_t> i420) {
    const int ySize = impl->width * impl->height;
    if (i420.size() != static_cast<std::size_t>(ySize * 3 / 2))
        throw std::invalid_argument("Invalid I420 frame size");
    SSourcePicture picture{};
    picture.iColorFormat = videoFormatI420;
    picture.iPicWidth = impl->width;
    picture.iPicHeight = impl->height;
    picture.iStride[0] = impl->width;
    picture.iStride[1] = picture.iStride[2] = impl->width / 2;
    // OpenH264's API takes mutable pointers but does not modify source pixels.
    picture.pData[0] = const_cast<std::uint8_t *>(i420.data());
    picture.pData[1] = picture.pData[0] + ySize;
    picture.pData[2] = picture.pData[1] + ySize / 4;
    SFrameBSInfo info{};
    if (impl->encoder->EncodeFrame(&picture, &info) != 0)
        throw std::runtime_error("H264 encoding failed");
    std::vector<std::uint8_t> output;
    for (int i = 0; i < info.iLayerNum; ++i) {
        const auto &layer = info.sLayerInfo[i];
        std::size_t bytes = 0;
        for (int n = 0; n < layer.iNalCount; ++n)
            bytes += static_cast<std::size_t>(layer.pNalLengthInByte[n]);
        output.insert(output.end(), layer.pBsBuf, layer.pBsBuf + bytes);
    }
    return output; // may be empty when the encoder skips a frame
}

I420Frame H264Codec::decode(std::span<const std::uint8_t> accessUnit) {
    if (accessUnit.empty() || accessUnit.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::invalid_argument("Invalid H264 access unit");
    unsigned char *planes[3]{};
    SBufferInfo info{};
    if (impl->decoder->DecodeFrameNoDelay(accessUnit.data(), static_cast<int>(accessUnit.size()), planes, &info) !=
        dsErrorFree)
        throw std::runtime_error("H264 decoding failed");
    if (info.iBufferStatus != 1)
        return {};
    const auto &picture = info.UsrData.sSystemBuffer;
    if (picture.iWidth < 16 || picture.iHeight < 16 || picture.iWidth > 4096 || picture.iHeight > 4096 ||
        picture.iWidth % 2 || picture.iHeight % 2 || !planes[0] || !planes[1] || !planes[2] ||
        picture.iStride[0] < picture.iWidth || picture.iStride[1] < picture.iWidth / 2)
        throw std::runtime_error("Unsupported decoded H264 picture");
    I420Frame frame{picture.iWidth, picture.iHeight, {}};
    const int ySize = frame.width * frame.height;
    frame.pixels.resize(ySize * 3 / 2);
    for (int plane = 0; plane < 3; ++plane) {
        const int width = plane ? frame.width / 2 : frame.width;
        const int height = plane ? frame.height / 2 : frame.height;
        const int stride = picture.iStride[plane ? 1 : 0];
        const int offset = plane == 0 ? 0 : ySize + (plane - 1) * ySize / 4;
        for (int row = 0; row < height; ++row)
            std::copy_n(planes[plane] + row * stride, width, frame.pixels.data() + offset + row * width);
    }
    return frame;
}

void H264Codec::requestKeyframe() {
    if (impl->encoder->ForceIntraFrame(true) != 0)
        throw std::runtime_error("Cannot request H264 keyframe");
}
