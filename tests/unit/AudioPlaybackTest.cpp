#include "media/AudioPlayback.h"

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
};

QTEST_GUILESS_MAIN(AudioPlaybackTest)
#include "AudioPlaybackTest.moc"
