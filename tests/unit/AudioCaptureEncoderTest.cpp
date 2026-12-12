#include "media/AudioCaptureEncoder.h"
#include "media/AudioManager.h"

#include <QSignalSpy>
#include <QTest>

class AudioCaptureEncoderTest : public QObject {
    Q_OBJECT
  private slots:
    void captureAndReset() {
        AudioCaptureEncoder capture;
        QSignalSpy packets(&capture, &AudioCaptureEncoder::packetReady);
        QSignalSpy errors(&capture, &AudioCaptureEncoder::errorOccurred);
        QAudioFormat format;
        format.setSampleRate(48000);
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::Int16);
        const QByteArray pcm(1922, '\0');
        capture.processPcm(pcm, format);
        QCOMPARE(packets.size(), 1);
        QCOMPARE(packets[0][1].toULongLong(), 0);
        OpusCodec decoder;
        const auto packet = packets[0][0].toByteArray();
        QCOMPARE(decoder
                     .decode({reinterpret_cast<const std::uint8_t *>(packet.constData()),
                              static_cast<std::size_t>(packet.size())})
                     .size(),
                 std::size_t(960));
        capture.processPcm(pcm, format);
        QCOMPARE(packets.size(), 2);
        QCOMPARE(packets[1][1].toULongLong(), 960);
        capture.reset();
        capture.processPcm(pcm, format);
        QCOMPARE(packets.size(), 3);
        QCOMPARE(packets[2][1].toULongLong(), 1920);
        format.setSampleRate(0);
        capture.processPcm(pcm, format);
        QCOMPARE(errors.size(), 1);
    }

    void resetFromCallback() {
        AudioCaptureEncoder capture;
        QAudioFormat format;
        format.setSampleRate(48000);
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::Int16);
        int count = 0;
        connect(&capture, &AudioCaptureEncoder::packetReady, &capture, [&](const QByteArray &, quint64) {
            ++count;
            capture.reset();
        });
        capture.processPcm(QByteArray(6000, '\0'), format);
        QCOMPARE(count, 1);
    }

    void managerLifecycle() {
        AudioCaptureEncoder capture;
        AudioManager manager;
        QSignalSpy packets(&capture, &AudioCaptureEncoder::packetReady);
        QAudioFormat format;
        format.setSampleRate(48000);
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::Int16);
        const QByteArray pcm(1922, '\0');
        capture.setAudioManager(&manager);
        emit manager.pcmAvailable(pcm, format);
        emit manager.pcmAvailable(pcm, format);
        QCOMPARE(packets.size(), 2);
        QCOMPARE(packets[1][1].toULongLong(), 960);
        emit manager.selectedInputChanged();
        emit manager.pcmAvailable(pcm, format);
        QCOMPARE(packets[2][1].toULongLong(), 1920);
        capture.setAudioManager(nullptr);
        emit manager.pcmAvailable(pcm, format);
        QCOMPARE(packets.size(), 3);
    }
};

QTEST_GUILESS_MAIN(AudioCaptureEncoderTest)
#include "AudioCaptureEncoderTest.moc"
