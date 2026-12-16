#include "media/H264Codec.h"

#include <QTest>
#include <algorithm>
#include <stdexcept>

class H264CodecTest : public QObject {
    Q_OBJECT
  private slots:
    void roundTrip() {
        constexpr int width = 160, height = 120, ySize = width * height;
        H264Codec sender(width, height), receiver(width, height);
        std::vector<std::uint8_t> pixels(ySize * 3 / 2, 128);
        for (int i = 0; i < 8; ++i) {
            std::fill_n(pixels.begin(), ySize, static_cast<std::uint8_t>(40 + 20 * i));
            if (i == 4)
                sender.requestKeyframe();
            const auto packet = sender.encode(pixels);
            QVERIFY(!packet.empty());
            const auto frame = receiver.decode(packet);
            QCOMPARE(frame.width, width);
            QCOMPARE(frame.height, height);
            QCOMPARE(frame.pixels.size(), pixels.size());
            QVERIFY(std::abs(int(frame.pixels[ySize / 2]) - (40 + 20 * i)) < 15);
        }
    }

    void invalidInput() {
        QVERIFY_EXCEPTION_THROWN(H264Codec(15, 120), std::invalid_argument);
        H264Codec codec(160, 120);
        QVERIFY_EXCEPTION_THROWN(codec.encode(std::vector<std::uint8_t>(10)), std::invalid_argument);
        QVERIFY_EXCEPTION_THROWN(codec.decode({}), std::invalid_argument);
    }
};

QTEST_GUILESS_MAIN(H264CodecTest)
#include "H264CodecTest.moc"
