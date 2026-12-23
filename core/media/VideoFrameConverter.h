#pragma once

#include "media/H264Codec.h"

#include <QVideoFrame>

I420Frame videoFrameToI420(const QVideoFrame &frame);

QVideoFrame i420ToVideoFrame(const I420Frame &frame);
