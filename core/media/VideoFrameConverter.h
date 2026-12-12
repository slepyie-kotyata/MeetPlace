#pragma once

#include "media/H264Codec.h"

#include <QVideoFrame>

// CPU fallback for the codec PoC. Call in the frame's owning Qt thread.
// Uses Qt's frame-to-image conversion, then limited-range BT.601 I420.
I420Frame videoFrameToI420(const QVideoFrame &frame);

// The returned frame owns a copy, independent of the decoder's buffers.
QVideoFrame i420ToVideoFrame(const I420Frame &frame);
