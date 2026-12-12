#include <QtTest>

#include <rtc/h264rtpdepacketizer.hpp>
#include <rtc/h264rtppacketizer.hpp>
#include <rtc/rtpdepacketizer.hpp>
#include <rtc/rtppacketizer.hpp>

class RtpPacketizerTest : public QObject {
    Q_OBJECT
  private slots:
    void opusPayloadRoundTrip() {
        auto config = std::make_shared<rtc::RtpPacketizationConfig>(1234, "test", 111, 48000);
        rtc::OpusRtpPacketizer packetizer(config);
        rtc::RtpDepacketizer depacketizer(48000);
        rtc::binary payload{std::byte{0x11}, std::byte{0x22}, std::byte{0x33}};
        rtc::message_vector messages{rtc::make_message(payload.begin(), payload.end())};
        packetizer.outgoing(messages, {});
        QCOMPARE(messages.size(), size_t(1));
        QVERIFY(messages.front()->size() > payload.size());
        depacketizer.incomingChain(messages, {});
        QCOMPARE(messages.size(), size_t(1));
        QVERIFY(std::equal(payload.begin(), payload.end(), messages.front()->begin(), messages.front()->end()));
        QCOMPARE(messages.front()->frameInfo->payloadType, uint8_t(111));
    }

    void h264FragmentedPayloadRoundTrip() {
        auto config = std::make_shared<rtc::RtpPacketizationConfig>(5678, "test", 96, 90000);
        rtc::H264RtpPacketizer packetizer(rtc::NalUnit::Separator::StartSequence, config, 200);
        rtc::H264RtpDepacketizer depacketizer(rtc::NalUnit::Separator::StartSequence);
        rtc::binary payload{std::byte{0}, std::byte{0}, std::byte{0}, std::byte{1}, std::byte{0x65}};
        payload.insert(payload.end(), 1000, std::byte{0x55});
        rtc::message_vector messages{rtc::make_message(payload.begin(), payload.end())};
        packetizer.outgoing(messages, {});
        QVERIFY(messages.size() > 1);
        depacketizer.incomingChain(messages, {});
        QCOMPARE(messages.size(), size_t(1));
        QVERIFY(std::equal(payload.begin(), payload.end(), messages.front()->begin(), messages.front()->end()));
        QCOMPARE(messages.front()->frameInfo->payloadType, uint8_t(96));
    }
};

QTEST_GUILESS_MAIN(RtpPacketizerTest)
#include "RtpPacketizerTest.moc"
