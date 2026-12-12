#include "media/PcmConverter.h"

#include <QTest>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

class PcmConverterTest : public QObject {
    Q_OBJECT
  private slots:
    void splitInput() {
        QAudioFormat format;
        format.setSampleRate(44100);
        format.setChannelCount(2);
        format.setSampleFormat(QAudioFormat::Int16);
        std::vector<std::int16_t> pcm(4411 * 2);
        for (int i = 0; i < 4411; ++i) {
            pcm[i * 2] = static_cast<std::int16_t>(12000 * std::sin(2 * 3.141592653589793 * i * 440 / 44100));
            pcm[i * 2 + 1] = pcm[i * 2];
        }
        auto bytes = std::as_bytes(std::span(pcm));
        PcmConverter whole(format), split(format);
        const auto expected = whole.convert(bytes);
        std::vector<std::int16_t> actual;
        for (std::size_t i = 0; i < bytes.size(); i += 137) {
            auto output = split.convert(bytes.subspan(i, std::min<std::size_t>(137, bytes.size() - i)));
            actual.insert(actual.end(), output.begin(), output.end());
        }
        QCOMPARE(actual, expected);
        QCOMPARE(actual.size(), std::size_t(4800));
        QVERIFY(*std::max_element(actual.begin(), actual.end()) > 10000);
    }

    void formatsAndErrors() {
        QAudioFormat format;
        format.setSampleRate(48000);
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::UInt8);
        PcmConverter converter(format);
        const std::vector<std::uint8_t> input{0, 128, 255, 128};
        const auto output = converter.convert(std::as_bytes(std::span(input)));
        QCOMPARE(output.size(), std::size_t(3));
        QCOMPARE(output[0], -32768);
        QCOMPARE(output[1], 0);
        QCOMPARE(output[2], 32512);
        format.setSampleRate(0);
        QVERIFY_EXCEPTION_THROWN((void)PcmConverter{format}, std::invalid_argument);
    }

    void floatAndInt32() {
        QAudioFormat format;
        format.setSampleRate(48000);
        format.setChannelCount(2);
        format.setSampleFormat(QAudioFormat::Float);
        PcmConverter floatConverter(format);
        const std::vector<float> input{1.0f, -1.0f, 2.0f, 0.0f, std::numeric_limits<float>::quiet_NaN(),
                                       0.0f, 0.0f,  0.0f};
        const auto output = floatConverter.convert(std::as_bytes(std::span(input)));
        QCOMPARE(output.size(), std::size_t(3));
        QCOMPARE(output[0], 0);
        QCOMPARE(output[1], 16384);
        QCOMPARE(output[2], 0);

        format.setSampleFormat(QAudioFormat::Int32);
        format.setChannelCount(1);
        PcmConverter int32Converter(format);
        const std::vector<std::int32_t> ints{INT32_MIN, INT32_MAX, 0};
        const auto int32Output = int32Converter.convert(std::as_bytes(std::span(ints)));
        QCOMPARE(int32Output.size(), std::size_t(2));
        QCOMPARE(int32Output[0], -32768);
        QCOMPARE(int32Output[1], 32767);
    }
};

QTEST_GUILESS_MAIN(PcmConverterTest)
#include "PcmConverterTest.moc"
