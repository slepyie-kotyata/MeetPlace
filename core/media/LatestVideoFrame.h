#pragma once

#include <QVideoFrame>
#include <mutex>
#include <optional>

// Single-slot handoff. The producer must provide a frame whose lifetime and
// backend permit use by the consumer thread; this class does not map frames.
class LatestVideoFrame {
  public:
    bool push(QVideoFrame frame);
    std::optional<QVideoFrame> take();
    void close();

  private:
    std::mutex mutex;
    std::optional<QVideoFrame> latest;
    bool closed = false;
};
