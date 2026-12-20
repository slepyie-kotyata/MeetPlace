#pragma once

#include <QVideoFrame>
#include <mutex>
#include <optional>

class LatestVideoFrame {
  public:
    bool push(QVideoFrame frame); // новый кадр заменяет старый
    std::optional<QVideoFrame> take();
    void close();

  private:
    std::mutex mutex;
    std::optional<QVideoFrame> latest;
    bool closed = false;
};
