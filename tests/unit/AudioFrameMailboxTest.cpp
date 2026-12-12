#include "media/AudioFrameMailbox.h"

#include <QSignalSpy>
#include <QTest>
#include <thread>

class AudioFrameMailboxTest : public QObject {
    Q_OBJECT
  private slots:
    void deliveryAndClose() {
        auto mailbox = std::make_unique<AudioFrameMailbox>();
        auto handle = mailbox->handle();
        QSignalSpy frames(mailbox.get(), &AudioFrameMailbox::frameReady);
        auto accepted = AudioFrameMailbox::PostResult::Error;
        std::thread producer([&] { accepted = AudioFrameMailbox::post(handle, QByteArray(1920, 'a'), 960); });
        producer.join();
        QCOMPARE(accepted, AudioFrameMailbox::PostResult::Queued);
        QTRY_COMPARE(frames.size(), 1);
        QCOMPARE(frames[0][1].toUInt(), 960u);
        QCOMPARE(AudioFrameMailbox::post(handle, QByteArray(AudioFrameMailbox::MaxQueuedBytes, 'b'), 0),
                 AudioFrameMailbox::PostResult::Queued);
        QCOMPARE(AudioFrameMailbox::post(handle, QByteArray(1, 'c'), 0), AudioFrameMailbox::PostResult::Full);
        mailbox->close();
        QCoreApplication::processEvents();
        QCOMPARE(frames.size(), 1);
        mailbox.reset();
        QCOMPARE(AudioFrameMailbox::post(handle, QByteArray(2, 'd'), 0), AudioFrameMailbox::PostResult::Closed);
    }

    void destructionDuringPost() {
        auto mailbox = std::make_unique<AudioFrameMailbox>();
        auto handle = mailbox->handle();
        std::thread producer([handle] {
            for (int i = 0; i < 10000; ++i)
                if (AudioFrameMailbox::post(handle, QByteArray(1920, '\0'), i) == AudioFrameMailbox::PostResult::Closed)
                    break;
        });
        mailbox.reset();
        producer.join();
        QCOMPARE(AudioFrameMailbox::post(handle, QByteArray(2, '\0'), 0), AudioFrameMailbox::PostResult::Closed);
    }
};

QTEST_GUILESS_MAIN(AudioFrameMailboxTest)
#include "AudioFrameMailboxTest.moc"
