#include "media/OpusFrameEncoder.h"

#include <QTest>
#include <stdexcept>

class OpusFrameEncoderTest : public QObject {
    Q_OBJECT
  private slots:
    void chunksAndTimestamps() {
        OpusFrameEncoder encoder;
        OpusCodec decoder;
        const std::vector<std::int16_t> pcm(2300, 2000);
        QVERIFY(encoder.push(std::span(pcm).first(300)).empty());
        auto first = encoder.push(std::span(pcm).subspan(300, 1000));
        QCOMPARE(first.size(), std::size_t(1));
        QCOMPARE(first[0].timestamp, std::uint64_t(0));
        QCOMPARE(decoder.decode(first[0].packet).size(), std::size_t(OpusCodec::FrameSamples));
        auto second = encoder.push(std::span(pcm).subspan(1300));
        QCOMPARE(second.size(), std::size_t(1));
        QCOMPARE(second[0].timestamp, std::uint64_t(960));
        QCOMPARE(decoder.decode(second[0].packet).size(), std::size_t(OpusCodec::FrameSamples));
        QVERIFY_EXCEPTION_THROWN(encoder.push(std::vector<std::int16_t>(48001)), std::invalid_argument);
    }
};

QTEST_GUILESS_MAIN(OpusFrameEncoderTest)
#include "OpusFrameEncoderTest.moc"
