#include "media/OpusCodec.h"
#include "media/OpusReceiveDecoder.h"

#include <QTest>
#include <cmath>
#include <stdexcept>
#include <thread>

class OpusCodecTest : public QObject {
    Q_OBJECT
  private slots:
    void closeDuringDecode() {
        OpusCodec sender;
        const auto packet = sender.encode(std::vector<std::int16_t>(OpusCodec::FrameSamples, 1000));
        auto receiver = std::make_shared<OpusReceiveDecoder>();
        std::thread worker([receiver, packet] {
            for (int i = 0; i < 100; ++i)
                if (!receiver->decode(packet))
                    break;
        });
        receiver->close();
        worker.join();
        QVERIFY(!receiver->decode(packet));
        receiver->close();
    }
    void roundTrip() {
        OpusCodec sender, receiver;
        std::vector<std::int16_t> input(OpusCodec::FrameSamples);
        double energy = 0;
        for (int frame = 0; frame < 20; ++frame) {
            for (int i = 0; i < OpusCodec::FrameSamples; ++i)
                input[i] = static_cast<std::int16_t>(
                    12000 * std::sin(2 * 3.141592653589793 * 440 * (frame * input.size() + i) / 48000));
            const auto packet = sender.encode(input);
            QVERIFY(!packet.empty());
            const auto output = receiver.decode(packet);
            QCOMPARE(output.size(), input.size());
            for (auto sample : output)
                energy += double(sample) * sample;
        }
        QVERIFY(energy > 1e9);
    }

    void invalidInput() {
        OpusCodec codec;
        QVERIFY_EXCEPTION_THROWN(codec.encode(std::vector<std::int16_t>(10)), std::invalid_argument);
        QVERIFY_EXCEPTION_THROWN(codec.decode({}), std::invalid_argument);
        QVERIFY_EXCEPTION_THROWN(codec.decode(std::vector<std::uint8_t>(1276)), std::invalid_argument);
    }
};

QTEST_GUILESS_MAIN(OpusCodecTest)
#include "OpusCodecTest.moc"
