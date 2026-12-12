#pragma once

#include <QByteArray>
#include <QObject>
#include <memory>

// Thread-safe producer handle, safe to retain after the Qt mailbox is deleted.
class AudioFrameMailbox : public QObject {
    Q_OBJECT
  public:
    struct State;
    using Handle = std::shared_ptr<State>;
    enum class PostResult { Queued, Full, Closed, Invalid, Error };
    static constexpr qsizetype MaxQueuedBytes = 48000 * 2 * 120 / 1000;
    explicit AudioFrameMailbox(QObject *parent = nullptr);
    ~AudioFrameMailbox() override;
    Handle handle() const;
    static PostResult post(const Handle &handle, QByteArray pcm, quint32 timestamp);
    void close();

  signals:
    void frameReady(const QByteArray &pcm, quint32 timestamp);

  private:
    Handle state;
};
