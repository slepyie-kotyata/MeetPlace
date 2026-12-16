#include "media/VideoFrameConverter.h"

#include <QImage>
#include <QTest>
#include <stdexcept>

class VideoFrameConverterTest : public QObject {
    Q_OBJECT
  private slots:
    void colors() {
        constexpr int width = 160, height = 120, ySize = width * height;
        QImage image(width, height, QImage::Format_RGBA8888);
        image.fill(Qt::red);
        auto output = videoFrameToI420(QVideoFrame(image));
        QCOMPARE(output.width, width);
        QCOMPARE(output.height, height);
        QCOMPARE(output.pixels.size(), std::size_t(ySize * 3 / 2));
        QCOMPARE(output.pixels[0], 82);
        QCOMPARE(output.pixels[ySize], 90);
        QCOMPARE(output.pixels[ySize + ySize / 4], 240);
        H264Codec encoder(width, height), decoder(width, height);
        const auto decoded = decoder.decode(encoder.encode(output.pixels));
        QCOMPARE(decoded.width, width);
        QVERIFY(std::abs(int(decoded.pixels[0]) - 82) < 12);
        auto result = i420ToVideoFrame(decoded);
        QVERIFY(result.map(QVideoFrame::ReadOnly));
        QCOMPARE(result.bits(0)[0], decoded.pixels[0]);
        QCOMPARE(result.bits(1)[0], decoded.pixels[ySize]);
        QCOMPARE(result.bits(2)[0], decoded.pixels[ySize + ySize / 4]);
        result.unmap();
    }

    void invalid() {
        QVERIFY_EXCEPTION_THROWN(videoFrameToI420(QVideoFrame()), std::invalid_argument);
        QImage odd(161, 120, QImage::Format_RGBA8888);
        QVERIFY_EXCEPTION_THROWN(videoFrameToI420(QVideoFrame(odd)), std::invalid_argument);
        QVERIFY_EXCEPTION_THROWN(i420ToVideoFrame({160, 120, {}}), std::invalid_argument);
    }
};

QTEST_GUILESS_MAIN(VideoFrameConverterTest)
#include "VideoFrameConverterTest.moc"
