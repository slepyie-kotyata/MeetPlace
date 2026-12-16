#include "media/LatestVideoFrame.h"

#include <utility>

bool LatestVideoFrame::push(QVideoFrame frame) {
    if (!frame.isValid())
        return false;
    std::lock_guard lock(mutex);
    if (closed)
        return false;
    latest = std::move(frame);
    return true;
}

std::optional<QVideoFrame> LatestVideoFrame::take() {
    std::lock_guard lock(mutex);
    return std::exchange(latest, std::nullopt);
}

void LatestVideoFrame::close() {
    std::lock_guard lock(mutex);
    closed = true;
    latest.reset();
}
