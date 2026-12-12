#include "call/PeerManager.h"
#include "media/H264Codec.h"
#include "media/OpusCodec.h"
#include "media/OpusFrameEncoder.h"
#include "media/OpusTrackSender.h"
#include "media/PcmConverter.h"
#include "media/VideoFrameConverter.h"

#include <QImage>
#include <QTest>
#include <rtc/h264rtpdepacketizer.hpp>
#include <rtc/h264rtppacketizer.hpp>
#include <rtc/rtpdepacketizer.hpp>
#include <rtc/rtppacketizer.hpp>

#include <atomic>
#include <mutex>

namespace {
struct Receiver {
    std::mutex mutex;
    OpusCodec audio;
    H264Codec video{160, 120};
    std::vector<std::uint32_t> audioTimestamps, videoTimestamps;
    bool failed = false;
};

struct Endpoint {
    std::shared_ptr<rtc::Track> audio, video;
    std::shared_ptr<Receiver> receiver = std::make_shared<Receiver>();
    OpusFrameEncoder audioEncoder;
    H264Codec videoEncoder{160, 120};
};

void prepare(Endpoint &endpoint, const std::shared_ptr<rtc::PeerConnection> &connection, unsigned int ssrc) {
    rtc::Description::Audio audio("audio", rtc::Description::Direction::SendRecv);
    audio.addOpusCodec(111);
    audio.addSSRC(ssrc, "audio");
    endpoint.audio = connection->addTrack(audio);
    auto audioHandler = std::make_shared<rtc::OpusRtpPacketizer>(
        std::make_shared<rtc::RtpPacketizationConfig>(ssrc, "audio", 111, 48000));
    audioHandler->addToChain(std::make_shared<rtc::RtpDepacketizer>(48000));
    endpoint.audio->setMediaHandler(audioHandler);
    endpoint.audio->onFrame([state = endpoint.receiver](rtc::binary bytes, rtc::FrameInfo info) {
        std::lock_guard lock(state->mutex);
        try {
            const auto *data = reinterpret_cast<const std::uint8_t *>(bytes.data());
            if (state->audio.decode({data, bytes.size()}).size() != OpusCodec::FrameSamples)
                state->failed = true;
            state->audioTimestamps.push_back(info.timestamp);
        } catch (...) {
            state->failed = true;
        }
    });
    rtc::Description::Video video("video", rtc::Description::Direction::SendRecv);
    // PoC parameters are specific to 160x120 at 30 fps, not a general SDP policy.
    video.addH264Codec(96, "packetization-mode=1;profile-level-id=42c00d;level-asymmetry-allowed=1");
    video.addSSRC(ssrc + 1, "video");
    endpoint.video = connection->addTrack(video);
    auto videoHandler = std::make_shared<rtc::H264RtpPacketizer>(
        rtc::NalUnit::Separator::StartSequence,
        std::make_shared<rtc::RtpPacketizationConfig>(ssrc + 1, "video", 96, 90000));
    videoHandler->addToChain(std::make_shared<rtc::H264RtpDepacketizer>());
    endpoint.video->setMediaHandler(videoHandler);
    endpoint.video->onFrame([state = endpoint.receiver](rtc::binary bytes, rtc::FrameInfo info) {
        std::lock_guard lock(state->mutex);
        try {
            const auto *data = reinterpret_cast<const std::uint8_t *>(bytes.data());
            const auto frame = state->video.decode({data, bytes.size()});
            if (frame.width != 160 || frame.height != 120)
                state->failed = true;
            else if (!i420ToVideoFrame(frame).isValid())
                state->failed = true;
            state->videoTimestamps.push_back(info.timestamp);
        } catch (...) {
            state->failed = true;
        }
    });
}

bool received(const std::shared_ptr<Receiver> &state, std::size_t count) {
    std::lock_guard lock(state->mutex);
    return state->audioTimestamps.size() >= count && state->videoTimestamps.size() >= count;
}

bool containsNal(const std::vector<std::uint8_t> &bytes, int nalType) {
    for (std::size_t i = 2; i + 1 < bytes.size(); ++i)
        if (bytes[i - 2] == 0 && bytes[i - 1] == 0 && bytes[i] == 1 && (bytes[i + 1] & 31) == nalType)
            return true;
    return false;
}

bool matchesSpsProfile(const std::vector<std::uint8_t> &bytes) {
    for (std::size_t i = 2; i + 4 < bytes.size(); ++i)
        if (bytes[i - 2] == 0 && bytes[i - 1] == 0 && bytes[i] == 1 && (bytes[i + 1] & 31) == 7)
            return bytes[i + 2] == 0x42 && bytes[i + 3] == 0xc0 && bytes[i + 4] == 0x0d;
    return false;
}
} // namespace

class BidirectionalCodecTest : public QObject {
    Q_OBJECT
  private slots:
    void streamsAndReconnect() {
        PeerManager a, b;
        rtc::Configuration config;
        QVERIFY(a.setConfiguration(config));
        QVERIFY(b.setConfiguration(config));
        QString offer, answer;
        connect(&a, &PeerManager::localDescriptionReady, &b, [&](const QString &, const QString &, const QString &sdp) {
            offer = sdp;
            b.handleOffer("a", sdp);
        });
        connect(&b, &PeerManager::localDescriptionReady, &a, [&](const QString &, const QString &, const QString &sdp) {
            answer = sdp;
            a.handleAnswer("b", sdp);
        });
        connect(
            &a, &PeerManager::localIceCandidateReady, &b,
            [&](const QString &, const QString &candidate, const QString &mid) { b.handleIce("a", candidate, mid); });
        connect(
            &b, &PeerManager::localIceCandidateReady, &a,
            [&](const QString &, const QString &candidate, const QString &mid) { a.handleIce("b", candidate, mid); });
        for (int round = 0; round < 2; ++round) {
            Endpoint first, second;
            a.setPrepareMedia([&](const QString &, const auto &connection, bool offerer) {
                if (!offerer)
                    return false;
                prepare(first, connection, 1000);
                return true;
            });
            b.setPrepareMedia([&](const QString &, const auto &connection, bool offerer) {
                if (offerer)
                    return false;
                prepare(second, connection, 2000);
                return true;
            });
            QVERIFY(a.createPeer("b"));
            QVERIFY(b.createPeer("a"));
            a.createOffer("b");
            QTRY_VERIFY_WITH_TIMEOUT(first.audio && first.video && second.audio && second.video &&
                                         first.audio->isOpen() && first.video->isOpen() && second.audio->isOpen() &&
                                         second.video->isOpen(),
                                     15000);
            QVERIFY(offer.contains("a=sendrecv"));
            QVERIFY(answer.contains("a=sendrecv"));
            QVERIFY(offer.contains("opus/48000", Qt::CaseInsensitive));
            QVERIFY(answer.contains("H264/90000", Qt::CaseInsensitive));
            QVERIFY(offer.contains("packetization-mode=1;profile-level-id=42c00d"));
            QVERIFY(answer.contains("packetization-mode=1;profile-level-id=42c00d"));
            constexpr std::uint32_t base = UINT32_MAX - 500;
            OpusTrackSender firstSender(first.audio, base), secondSender(second.audio, base);
            QVERIFY(!firstSender.send({}, 0));
            QAudioFormat audioFormat;
            audioFormat.setSampleRate(48000);
            audioFormat.setChannelCount(1);
            audioFormat.setSampleFormat(QAudioFormat::Int16);
            PcmConverter firstConverter(audioFormat), secondConverter(audioFormat);
            // The streaming converter retains one sample for interpolation.
            const std::vector<std::int16_t> pcm(OpusCodec::FrameSamples + 1, 2000);
            QImage image(160, 120, QImage::Format_RGBA8888);
            image.fill(Qt::gray);
            const auto pixels = videoFrameToI420(QVideoFrame(image));
            for (int frame = 1; frame <= 5; ++frame) {
                if (frame == 4) {
                    first.videoEncoder.requestKeyframe();
                    second.videoEncoder.requestKeyframe();
                }
                for (auto [endpoint, converter, sender] : {std::tuple{&first, &firstConverter, &firstSender},
                                                           std::tuple{&second, &secondConverter, &secondSender}}) {
                    const auto input = std::span(pcm).first(frame == 1 ? pcm.size() : pcm.size() - 1);
                    const auto converted = converter->convert(std::as_bytes(input));
                    const auto audio = endpoint->audioEncoder.push(converted);
                    QCOMPARE(audio.size(), std::size_t(1));
                    const auto video = endpoint->videoEncoder.encode(pixels.pixels);
                    QVERIFY(!video.empty());
                    if (frame == 1 || frame == 4) {
                        QVERIFY(containsNal(video, 7));
                        QVERIFY(containsNal(video, 8));
                        QVERIFY(containsNal(video, 5));
                        QVERIFY(matchesSpsProfile(video));
                    }
                    QVERIFY(sender->send(QByteArray(reinterpret_cast<const char *>(audio[0].packet.data()),
                                                    static_cast<qsizetype>(audio[0].packet.size())),
                                         audio[0].timestamp));
                    endpoint->video->sendFrame(reinterpret_cast<const std::byte *>(video.data()), video.size(),
                                               rtc::FrameInfo(frame * 3000));
                }
                QTRY_VERIFY_WITH_TIMEOUT(received(first.receiver, frame) && received(second.receiver, frame), 5000);
            }
            for (const auto &state : {first.receiver, second.receiver}) {
                std::lock_guard lock(state->mutex);
                QVERIFY(!state->failed);
                QCOMPARE(state->audioTimestamps.size(), 5);
                QCOMPARE(state->videoTimestamps.size(), 5);
                for (int i = 0; i < 5; ++i) {
                    QCOMPARE(state->audioTimestamps[i], base + std::uint32_t(i * 960));
                    QCOMPARE(state->videoTimestamps[i], std::uint32_t((i + 1) * 3000));
                }
            }
            a.closeAll();
            b.closeAll();
            QTRY_VERIFY_WITH_TIMEOUT(!first.audio->isOpen(), 5000);
            QVERIFY(!firstSender.send(QByteArray(1, '\x11'), 0));
        }
    }
};

QTEST_GUILESS_MAIN(BidirectionalCodecTest)
#include "BidirectionalCodecTest.moc"
