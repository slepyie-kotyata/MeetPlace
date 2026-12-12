#include "call/PeerManager.h"
#include "media/AudioFrameMailbox.h"
#include "media/H264Codec.h"
#include "media/IncomingOpusTrack.h"
#include "media/OpusCodec.h"

#include <QTest>
#include <rtc/h264rtpdepacketizer.hpp>
#include <rtc/h264rtppacketizer.hpp>
#include <rtc/rtpdepacketizer.hpp>
#include <rtc/rtppacketizer.hpp>

#include <atomic>
#include <vector>

class MediaTrackTest : public QObject {
    Q_OBJECT
  private slots:
    void realCodecTracks() {
        PeerManager sender, receiver;
        rtc::Configuration config;
        QVERIFY(sender.setConfiguration(config));
        QVERIFY(receiver.setConfiguration(config));
        QObject::connect(
            &sender, &PeerManager::localDescriptionReady, &receiver,
            [&receiver](const QString &, const QString &, const QString &sdp) { receiver.handleOffer("sender", sdp); });
        QObject::connect(
            &receiver, &PeerManager::localDescriptionReady, &sender,
            [&sender](const QString &, const QString &, const QString &sdp) { sender.handleAnswer("receiver", sdp); });
        QObject::connect(&sender, &PeerManager::localIceCandidateReady, &receiver,
                         [&receiver](const QString &, const QString &candidate, const QString &mid) {
                             receiver.handleIce("sender", candidate, mid);
                         });
        QObject::connect(&receiver, &PeerManager::localIceCandidateReady, &sender,
                         [&sender](const QString &, const QString &candidate, const QString &mid) {
                             sender.handleIce("receiver", candidate, mid);
                         });

        std::shared_ptr<rtc::Track> audio, video;
        std::vector<std::shared_ptr<rtc::Track>> remoteTracks;
        struct ReceiveState {
            std::atomic_int audioFrames{0}, videoFrames{0};
            std::atomic_bool failed{false};
            H264Codec videoReceiver{160, 120};
        };
        const auto state = std::make_shared<ReceiveState>();
        AudioFrameMailbox audioMailbox;
        const auto audioHandle = audioMailbox.handle();
        std::unique_ptr<IncomingOpusTrack> incomingAudio;
        QObject::connect(&audioMailbox, &AudioFrameMailbox::frameReady, &audioMailbox,
                         [state](const QByteArray &pcm, quint32 timestamp) {
                             if (pcm.size() == OpusCodec::FrameSamples * int(sizeof(std::int16_t)) && timestamp == 960)
                                 ++state->audioFrames;
                             else
                                 state->failed = true;
                         });
        OpusCodec audioSender;
        H264Codec videoSender(160, 120);
        sender.setPrepareMedia([&](const QString &, const auto &connection, bool offerer) {
            if (!offerer)
                return false;
            rtc::Description::Audio audioDesc("audio", rtc::Description::Direction::SendOnly);
            audioDesc.addOpusCodec(111);
            audioDesc.addSSRC(1111, "audio");
            audio = connection->addTrack(audioDesc);
            audio->setMediaHandler(std::make_shared<rtc::OpusRtpPacketizer>(
                std::make_shared<rtc::RtpPacketizationConfig>(1111, "audio", 111, 48000)));
            rtc::Description::Video videoDesc("video", rtc::Description::Direction::SendOnly);
            videoDesc.addH264Codec(96);
            videoDesc.addSSRC(2222, "video");
            video = connection->addTrack(videoDesc);
            video->setMediaHandler(std::make_shared<rtc::H264RtpPacketizer>(
                rtc::NalUnit::Separator::StartSequence,
                std::make_shared<rtc::RtpPacketizationConfig>(2222, "video", 96, 90000)));
            return true;
        });
        QObject::connect(&receiver, &PeerManager::remoteTrackReady, &receiver,
                         [&](const QString &, const std::shared_ptr<rtc::Track> &track) {
                             remoteTracks.push_back(track);
                             if (track->mid() == "audio") {
                                 track->setMediaHandler(std::make_shared<rtc::RtpDepacketizer>(48000));
                                 incomingAudio = std::make_unique<IncomingOpusTrack>(track, audioHandle);
                             } else if (track->mid() == "video") {
                                 track->setMediaHandler(std::make_shared<rtc::H264RtpDepacketizer>());
                                 track->onFrame([state](rtc::binary bytes, rtc::FrameInfo) {
                                     try {
                                         const auto *data = reinterpret_cast<const std::uint8_t *>(bytes.data());
                                         auto frame = state->videoReceiver.decode({data, bytes.size()});
                                         if (frame.width == 160 && frame.height == 120)
                                             ++state->videoFrames;
                                     } catch (...) {
                                         state->failed = true;
                                     }
                                 });
                             }
                         });
        QVERIFY(sender.createPeer("receiver"));
        QVERIFY(receiver.createPeer("sender"));
        sender.createOffer("receiver");
        QTRY_VERIFY_WITH_TIMEOUT(audio && video && audio->isOpen() && video->isOpen() && remoteTracks.size() == 2,
                                 15000);
        const std::vector<std::int16_t> pcm(OpusCodec::FrameSamples, 1000);
        const std::vector<std::uint8_t> pixels(160 * 120 * 3 / 2, 128);
        const auto opus = audioSender.encode(pcm);
        const auto h264 = videoSender.encode(pixels);
        QVERIFY(!h264.empty());
        audio->sendFrame(reinterpret_cast<const std::byte *>(opus.data()), opus.size(), rtc::FrameInfo(960));
        video->sendFrame(reinterpret_cast<const std::byte *>(h264.data()), h264.size(), rtc::FrameInfo(3000));
        QTRY_VERIFY_WITH_TIMEOUT(state->audioFrames == 1 && state->videoFrames == 1, 5000);
        QVERIFY(!state->failed);
        QVERIFY(incomingAudio && !incomingAudio->failed());
        // Saturate the Qt mailbox without processing its queued events, then
        // deliver another real Opus frame on the WebRTC callback thread.
        QCOMPARE(AudioFrameMailbox::post(audioHandle, QByteArray(AudioFrameMailbox::MaxQueuedBytes, '\0'), 0),
                 AudioFrameMailbox::PostResult::Queued);
        audio->sendFrame(reinterpret_cast<const std::byte *>(opus.data()), opus.size(), rtc::FrameInfo(1920));
        // Do not run the Qt event loop while waiting: it would drain the mailbox.
        for (int i = 0; i < 100 && !incomingAudio->droppedFrames(); ++i)
            QTest::qSleep(20);
        QCOMPARE(incomingAudio->droppedFrames(), std::uint64_t(1));
        QVERIFY(!incomingAudio->failed());
        audioMailbox.close();
        incomingAudio->close();
        sender.closeAll();
        receiver.closeAll();
    }

    void sendTracksAndReconnect() {
        PeerManager sender, receiver;
        rtc::Configuration config;
        QVERIFY(sender.setConfiguration(config));
        QVERIFY(receiver.setConfiguration(config));
        QObject::connect(
            &sender, &PeerManager::localDescriptionReady, &receiver,
            [&receiver](const QString &, const QString &, const QString &sdp) { receiver.handleOffer("sender", sdp); });
        QObject::connect(
            &receiver, &PeerManager::localDescriptionReady, &sender,
            [&sender](const QString &, const QString &, const QString &sdp) { sender.handleAnswer("receiver", sdp); });
        QObject::connect(&sender, &PeerManager::localIceCandidateReady, &receiver,
                         [&receiver](const QString &, const QString &candidate, const QString &mid) {
                             receiver.handleIce("sender", candidate, mid);
                         });
        QObject::connect(&receiver, &PeerManager::localIceCandidateReady, &sender,
                         [&sender](const QString &, const QString &candidate, const QString &mid) {
                             sender.handleIce("receiver", candidate, mid);
                         });

        std::shared_ptr<rtc::Track> audio, video;
        std::vector<std::shared_ptr<rtc::Track>> remoteTracks;
        std::atomic_bool gotAudio{false}, gotVideo{false};
        const rtc::binary audioData{std::byte{0x11}, std::byte{0x22}};
        const rtc::binary videoData{std::byte{0}, std::byte{0},    std::byte{0},
                                    std::byte{1}, std::byte{0x65}, std::byte{0x55}};
        int closing = 0;
        sender.setPrepareMedia([&](const QString &, const auto &connection, bool offerer) {
            if (!offerer)
                return false;
            rtc::Description::Audio audioDesc("audio", rtc::Description::Direction::SendOnly);
            audioDesc.addOpusCodec(111);
            audioDesc.addSSRC(1111, "audio");
            audio = connection->addTrack(audioDesc);
            audio->setMediaHandler(std::make_shared<rtc::OpusRtpPacketizer>(
                std::make_shared<rtc::RtpPacketizationConfig>(1111, "audio", 111, 48000)));
            rtc::Description::Video videoDesc("video", rtc::Description::Direction::SendOnly);
            videoDesc.addH264Codec(96);
            videoDesc.addSSRC(2222, "video");
            video = connection->addTrack(videoDesc);
            video->setMediaHandler(std::make_shared<rtc::H264RtpPacketizer>(
                rtc::NalUnit::Separator::StartSequence,
                std::make_shared<rtc::RtpPacketizationConfig>(2222, "video", 96, 90000)));
            return true;
        });
        QObject::connect(&sender, &PeerManager::peerClosing, &sender, [&](const QString &) {
            ++closing;
            audio.reset();
            video.reset();
        });
        QObject::connect(
            &receiver, &PeerManager::remoteTrackReady, &receiver,
            [&](const QString &, const std::shared_ptr<rtc::Track> &track) {
                remoteTracks.push_back(track);
                if (track->mid() == "audio") {
                    track->setMediaHandler(std::make_shared<rtc::RtpDepacketizer>(48000));
                    track->onFrame([&](rtc::binary data, rtc::FrameInfo) { gotAudio = data == audioData; });
                } else if (track->mid() == "video") {
                    track->setMediaHandler(std::make_shared<rtc::H264RtpDepacketizer>());
                    track->onFrame([&](rtc::binary data, rtc::FrameInfo) { gotVideo = data == videoData; });
                }
            });
        for (int round = 0; round < 2; ++round) {
            gotAudio = false;
            gotVideo = false;
            QVERIFY(sender.createPeer("receiver"));
            QVERIFY(receiver.createPeer("sender"));
            sender.createOffer("receiver");
            QTRY_VERIFY_WITH_TIMEOUT(audio && video && audio->isOpen() && video->isOpen(), 15000);
            // Synthetic encoded-looking payloads test transport only, not codec validity.
            QTRY_VERIFY_WITH_TIMEOUT((audio->send(audioData), video->send(videoData), gotAudio && gotVideo), 5000);
            sender.closeAll();
            receiver.closeAll();
            remoteTracks.clear();
            QCOMPARE(closing, round + 1);
        }
    }
};

QTEST_GUILESS_MAIN(MediaTrackTest)
#include "MediaTrackTest.moc"
