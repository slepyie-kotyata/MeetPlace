#include "media/AudioPlayback.h"
#include "media/AudioFrameMailbox.h"
#include "media/IncomingAudioSession.h"

#include <QSignalSpy>
#include <QTest>
#include <limits>

class AudioPlaybackTest : public QObject {
    Q_OBJECT
  private slots:
    void unavailableDevice() {
        AudioPlayback playback;
        QSignalSpy errors(&playback, &AudioPlayback::errorOccurred);
        QSignalSpy drops(&playback, &AudioPlayback::audioDropped);
        QVERIFY(!playback.start(QAudioDevice{}));
        QVERIFY(!playback.active());
        QCOMPARE(errors.size(), 1);
        playback.play(QByteArray(1920, '\0'), 0);
        QCOMPARE(drops.size(), 1);
        QCOMPARE(drops[0][0].toLongLong(), 1920);
        playback.setVolume(std::numeric_limits<float>::quiet_NaN());
        playback.setVolume(2.0f);
        playback.stop();
        playback.stop();
    }

    void mailboxDelivery() {
        AudioPlayback playback;
        AudioFrameMailbox mailbox;
        QSignalSpy drops(&playback, &AudioPlayback::audioDropped);
        QVERIFY(playback.setMailbox(&mailbox));
        QCOMPARE(AudioFrameMailbox::post(mailbox.handle(), QByteArray(1920, '\0'), 0),
                 AudioFrameMailbox::PostResult::Queued);
        QTRY_COMPARE(drops.size(), 1);
        QVERIFY(playback.setMailbox(nullptr));
        QCOMPARE(AudioFrameMailbox::post(mailbox.handle(), QByteArray(1920, '\0'), 960),
                 AudioFrameMailbox::PostResult::Queued);
        QCoreApplication::processEvents();
        QCOMPARE(drops.size(), 1);
    }

    void sessionWithoutTrack() {
        IncomingAudioSession session;
        QSignalSpy errors(&session, &IncomingAudioSession::errorOccurred);
        QVERIFY(!session.start({}, QAudioDevice{}));
        QCOMPARE(errors.size(), 1);
        QVERIFY(!session.active());
        session.setVolume(0.5f);
        session.stop();
        session.stop();
    }
};

QTEST_GUILESS_MAIN(AudioPlaybackTest)
#include "AudioPlaybackTest.moc"
