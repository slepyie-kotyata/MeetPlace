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
        bool accepted = false;
        std::thread producer([&] { accepted = AudioFrameMailbox::post(handle, QByteArray(1920, 'a'), 960); });
        producer.join();
        QVERIFY(accepted);
        QTRY_COMPARE(frames.size(), 1);
        QCOMPARE(frames[0][1].toUInt(), 960u);
        QVERIFY(AudioFrameMailbox::post(handle, QByteArray(48000, 'b'), 0));
        QVERIFY(!AudioFrameMailbox::post(handle, QByteArray(1, 'c'), 0));
        mailbox->close();
        QCoreApplication::processEvents();
        QCOMPARE(frames.size(), 1);
        mailbox.reset();
        QVERIFY(!AudioFrameMailbox::post(handle, QByteArray(2, 'd'), 0));
    }

    void destructionDuringPost() {
        auto mailbox = std::make_unique<AudioFrameMailbox>();
        auto handle = mailbox->handle();
        std::thread producer([handle] {
            for (int i = 0; i < 10000; ++i)
                if (!AudioFrameMailbox::post(handle, QByteArray(1920, '\0'), i))
                    break;
        });
        mailbox.reset();
        producer.join();
        QVERIFY(!AudioFrameMailbox::post(handle, QByteArray(2, '\0'), 0));
    }
};

QTEST_GUILESS_MAIN(AudioFrameMailboxTest)
#include "AudioFrameMailboxTest.moc"
