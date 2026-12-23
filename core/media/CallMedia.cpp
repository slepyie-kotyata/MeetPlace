#include "media/CallMedia.h"

#include "call/CallController.h"
#include "media/AudioCaptureEncoder.h"
#include "media/AudioManager.h"
#include "media/H264Codec.h"
#include "media/IncomingAudioSession.h"
#include "media/LocalCameraManager.h"
#include "media/OpusTrackSender.h"
#include "media/VideoFrameConverter.h"

#include <QElapsedTimer>
#include <QImage>
#include <QPainter>
#include <QPointer>
#include <QRandomGenerator>
#include <QThreadPool>
#include <QTimer>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <rtc/h264rtpdepacketizer.hpp>
#include <rtc/h264rtppacketizer.hpp>
#include <rtc/plihandler.hpp>
#include <rtc/rtcpreceivingsession.hpp>
#include <rtc/rtcpsrreporter.hpp>
#include <rtc/rtpdepacketizer.hpp>
#include <rtc/rtppacketizer.hpp>
#include <unordered_map>
#include <utility>

namespace {
constexpr int Width = 160, Height = 120, Fps = 30;
constexpr int AudioPt = 111, VideoPt = 96;
constexpr auto VideoProfile = "packetization-mode=1;profile-level-id=42c00d;level-asymmetry-allowed=1";

struct EncodedVideo {
    rtc::binary bytes;
    quint32 timestamp;
    quint64 generation;
};

struct VideoEncoder {
    std::unique_ptr<H264Codec> codec;
    std::atomic_bool failed{false};
    std::atomic_bool keyframe{true};
    std::atomic_bool busy{false};
    std::mutex mutex;
    std::optional<EncodedVideo> ready;
};

class VideoFeedback : public rtc::MediaHandler {
  public:
    explicit VideoFeedback(std::function<void()> keyframe) : pli(std::move(keyframe)) {}

    void incoming(rtc::message_vector &messages, const rtc::message_callback &send) override {
        rtc::message_vector control;
        for (const auto &message : messages)
            if (message->type == rtc::Message::Control)
                control.push_back(message);
        pli.incoming(control, send);
    }

  private:
    rtc::PliHandler pli;
};

struct VideoReceiver {
    H264Codec codec{Width, Height};
    std::mutex mutex;
    bool enabled = true;
    quint64 generation = 0;
    QVideoFrame latest;
    std::weak_ptr<rtc::Track> track;
    std::chrono::steady_clock::time_point lastPli;
};

struct RemoteMedia {
    std::shared_ptr<rtc::Track> audio, video;
    std::unique_ptr<OpusTrackSender> audioSender;
    IncomingAudioSession audioSession;
    QTimer speakingTimeout;
    std::shared_ptr<VideoReceiver> receiver;
    QVideoFrame displayedFrame;
    quint32 videoBase = QRandomGenerator::global()->generate();

    ~RemoteMedia() {
        if (video)
            video->onFrame(nullptr);
    }
};
} // namespace

struct CallMedia::Impl {
    CallController &call;
    CallMedia &owner;
    AudioManager &audio;
    LocalCameraManager &camera;
    AudioCaptureEncoder capture;
    QVideoSink local, remote;
    bool hasLocalVideo = false;
    bool hasRemoteVideo = false;
    QMetaObject::Connection localOutput, remoteOutput;
    QTimer drain;
    QElapsedTimer clock;
    QThreadPool worker;
    std::shared_ptr<VideoEncoder> encoder;
    std::unordered_map<QString, std::unique_ptr<RemoteMedia>> peers;
    QHash<QString, QPointer<QVideoSink>> remoteOutputs;
    qint64 lastCapture = -1000;
    qint64 lastKeyframe = -1000;
    quint64 captureGeneration = 0;
    bool inRoom = false;

    Impl(CallController &call, CallMedia &owner, AudioManager &audio, LocalCameraManager &camera)
        : call(call), owner(owner), audio(audio), camera(camera) {
        worker.setMaxThreadCount(1);
        clock.start();
        drain.setInterval(15);
    }

    void report(const QString &message) {
        call.mediaError(QStringLiteral("call-media"), message);
    }

    bool prepare(const QString &id, const std::shared_ptr<rtc::PeerConnection> &connection, bool offerer) {
        if (peers.contains(id))
            return true;
        if (!offerer) {
            const auto offer = connection->remoteDescription();

            bool hasAudio = false, hasVideo = false;
            for (int i = 0; offer && i < offer->mediaCount(); ++i) {
                const auto entry = offer->media(i);
                if (const auto *media = std::get_if<const rtc::Description::Media *>(&entry)) {
                    if ((*media)->mid() == "audio" && (*media)->hasPayloadType(AudioPt)) {
                        const auto *opus = (*media)->rtpMap(AudioPt);
                        hasAudio = opus->format == "opus" && opus->clockRate == 48000;
                    }
                    if ((*media)->mid() == "video" && (*media)->hasPayloadType(VideoPt)) {
                        const auto *h264 = (*media)->rtpMap(VideoPt);
                        hasVideo = h264->format == "H264" && h264->clockRate == 90000 &&
                                   std::ranges::find(h264->fmtps, VideoProfile) != h264->fmtps.end();
                    }
                }
            }
            if (!hasAudio || !hasVideo) {
                report(QStringLiteral("Собеседник не предложил совместимые аудио и видео"));
                return true;
            }
        }
        auto peer = std::make_unique<RemoteMedia>();
        auto *random = QRandomGenerator::global();
        const auto audioSsrc = random->bounded(1u, UINT32_MAX);
        const auto videoSsrc = audioSsrc == UINT32_MAX - 1 ? 1 : audioSsrc + 1;
        const auto cname = std::to_string(random->generate64());

        // аудиотрек
        rtc::Description::Audio audioDesc("audio", rtc::Description::Direction::SendRecv);
        audioDesc.addOpusCodec(AudioPt);
        audioDesc.addSSRC(audioSsrc, cname);
        peer->audio = connection->addTrack(audioDesc);
        const auto audioConfig = std::make_shared<rtc::RtpPacketizationConfig>(audioSsrc, cname, AudioPt, 48000);
        auto audioHandler = std::make_shared<rtc::OpusRtpPacketizer>(audioConfig);
        // на приёме идём снизу вверх
        audioHandler->addToChain(std::make_shared<rtc::RtcpSrReporter>(audioConfig));
        audioHandler->addToChain(std::make_shared<rtc::RtpDepacketizer>(48000));
        audioHandler->addToChain(std::make_shared<rtc::RtcpReceivingSession>());
        peer->audio->setMediaHandler(audioHandler);
        peer->audioSender = std::make_unique<OpusTrackSender>(peer->audio, random->generate());
        QObject::connect(&peer->audioSession, &IncomingAudioSession::errorOccurred, &call,
                         [this](const QString &message) { report(message); });
        QObject::connect(&peer->audioSession, &IncomingAudioSession::frameDecoded, &owner,
                         [this, id](quint32 timestamp) { emit owner.audioFrameDecoded(id, timestamp); });
        peer->speakingTimeout.setSingleShot(true);
        peer->speakingTimeout.setTimerType(Qt::PreciseTimer);
        peer->speakingTimeout.setInterval(OpusFrameEncoder::HoldMilliseconds);
        QObject::connect(&peer->speakingTimeout, &QTimer::timeout, &owner,
                         [this, id] { call.setPeerSpeaking(id, false); });
        QObject::connect(&peer->audioSession, &IncomingAudioSession::voiceDetected, &owner,
                         [this, id, timer = &peer->speakingTimeout] {
                             timer->start();
                             call.setPeerSpeaking(id, true);
                         });
        peer->audioSession.setVolume(audio.outputVolume());
        peer->audioSession.start(peer->audio, audio.outputDevice());

        // видеотрек
        rtc::Description::Video videoDesc("video", rtc::Description::Direction::SendRecv);
        videoDesc.addH264Codec(VideoPt, VideoProfile);
        videoDesc.addSSRC(videoSsrc, cname);
        peer->video = connection->addTrack(videoDesc);
        const auto videoConfig = std::make_shared<rtc::RtpPacketizationConfig>(videoSsrc, cname, VideoPt, 90000);
        auto videoHandler =
            std::make_shared<rtc::H264RtpPacketizer>(rtc::NalUnit::Separator::StartSequence, videoConfig);
        videoHandler->addToChain(std::make_shared<rtc::RtcpSrReporter>(videoConfig));
        videoHandler->addToChain(std::make_shared<rtc::H264RtpDepacketizer>());
        videoHandler->addToChain(std::make_shared<rtc::RtcpReceivingSession>());
        videoHandler->addToChain(std::make_shared<VideoFeedback>([state = encoder] { state->keyframe = true; }));
        peer->video->setMediaHandler(videoHandler);
        peer->receiver = std::make_shared<VideoReceiver>();
        peer->receiver->track = peer->video;
        peer->video->onFrame([state = peer->receiver](rtc::binary bytes, rtc::FrameInfo) {
            if (bytes.empty() || bytes.size() > 256 * 1024)
                return;
            quint64 generation;
            {
                std::lock_guard guard(state->mutex);
                if (!state->enabled)
                    return;
                generation = state->generation;
            }
            try {
                const auto *data = reinterpret_cast<const std::uint8_t *>(bytes.data());
                auto decoded = state->codec.decode({data, bytes.size()});
                if (!decoded.pixels.empty()) {
                    auto frame = i420ToVideoFrame(decoded);
                    std::lock_guard guard(state->mutex);
                    // камера собеседника могла выключиться
                    if (generation == state->generation)
                        state->latest = std::move(frame);
                }
            } catch (const std::exception &) {
                const auto now = std::chrono::steady_clock::now();
                if (now - state->lastPli >= std::chrono::seconds(1)) {
                    state->lastPli = now;
                    if (const auto track = state->track.lock(); track && track->isOpen())
                        track->requestKeyframe();
                }
            }
        });
        peers.emplace(id, std::move(peer));
        encoder->keyframe = true;
        return true;
    }

    void cameraFrame(const QVideoFrame &frame) {
        if (!inRoom || !call.isCameraEnabled())
            return;
        local.setVideoFrame(frame);
        if (peers.empty() || encoder->busy || clock.elapsed() - lastCapture < 1000 / Fps)
            return;
        lastCapture = clock.elapsed();
        const auto image = frame.toImage();
        if (image.isNull()) {
            report(QStringLiteral("Кадр камеры недоступен для кодирования"));
            return;
        }
        const auto scaled = image.scaled(Width, Height, Qt::KeepAspectRatio, Qt::FastTransformation);
        QImage owned(Width, Height, QImage::Format_RGBA8888);
        owned.fill(Qt::black);
        {
            QPainter painter(&owned);
            painter.drawImage((Width - scaled.width()) / 2, (Height - scaled.height()) / 2, scaled);
        }
        const auto timestamp = static_cast<quint32>(lastCapture * 90); // миллисекунды в такты RTP (90 кГц)
        if (lastCapture - lastKeyframe >= 1000) {
            encoder->keyframe = true;
            lastKeyframe = lastCapture;
        }
        encoder->busy = true;
        worker.start([state = encoder, owned = std::move(owned), timestamp, generation = captureGeneration] {
            try {
                if (!state->codec)
                    state->codec = std::make_unique<H264Codec>(Width, Height, Fps);
                if (state->keyframe.exchange(false))
                    state->codec->requestKeyframe();
                const auto pixels = videoFrameToI420(QVideoFrame(owned));
                auto bytes = state->codec->encode(pixels.pixels);
                if (!bytes.empty()) {
                    const auto *begin = reinterpret_cast<const std::byte *>(bytes.data());
                    std::lock_guard guard(state->mutex);
                    state->ready = EncodedVideo{rtc::binary(begin, begin + bytes.size()), timestamp, generation};
                }
            } catch (const std::exception &) {
                state->failed = true;
            }
            state->busy = false;
        });
    }

    // отправка и показ видео
    void deliverVideo() {
        std::optional<EncodedVideo> packet;
        {
            std::lock_guard guard(encoder->mutex);
            packet = std::exchange(encoder->ready, std::nullopt);
        }
        for (auto &[id, peer] : peers) {
            // кадр со старого включения камеры
            if (packet && packet->generation == captureGeneration && call.isCameraEnabled() && peer->video->isOpen()) {
                try {
                    peer->video->sendFrame(packet->bytes, rtc::FrameInfo(peer->videoBase + packet->timestamp));
                } catch (const std::exception &) {
                    encoder->keyframe = true;
                }
            }
            QVideoFrame frame;
            {
                std::lock_guard guard(peer->receiver->mutex);
                frame = std::exchange(peer->receiver->latest, {});
            }
            if (frame.isValid()) {
                const bool wasAvailable = peer->displayedFrame.isValid();
                peer->displayedFrame = frame;
                if (auto output = remoteOutputs.value(id))
                    output->setVideoFrame(frame);
                if (!wasAvailable)
                    emit owner.remotePeerVideoAvailableChanged(id, true);
                remote.setVideoFrame(frame);
            }
        }
        if (encoder->failed.exchange(false))
            report(QStringLiteral("Не удалось закодировать видеокадр"));
    }

    void updateState(bool active) {
        if (active == inRoom)
            return;
        inRoom = active;
        if (active) {
            encoder = std::make_shared<VideoEncoder>();
            capture.setThreshold(audio.inputThreshold());
            drain.start();
        } else {
            drain.stop();
            capture.setAudioManager(nullptr);
            local.setVideoFrame({});
            remote.setVideoFrame({});
        }
        if (!active) {
            audio.onMicToggleRequested(false);
            camera.onCameraToggleRequested(false);
        }
    }
};

CallMedia::CallMedia(CallController &controller, AudioManager &audio, LocalCameraManager &camera)
    : impl(std::make_unique<Impl>(controller, *this, audio, camera)) {
    auto &state = *impl;
    connect(&state.local, &QVideoSink::videoFrameChanged, this, [this, &state](const QVideoFrame &frame) {
        if (std::exchange(state.hasLocalVideo, frame.isValid()) != frame.isValid())
            emit localVideoAvailableChanged();
    });
    connect(&state.remote, &QVideoSink::videoFrameChanged, this, [this, &state](const QVideoFrame &frame) {
        if (std::exchange(state.hasRemoteVideo, frame.isValid()) != frame.isValid())
            emit remoteVideoAvailableChanged();
    });
    auto *manager = controller.getPeerManager();
    manager->setPrepareMedia([&state](const QString &id, const auto &connection, bool offerer) {
        return state.inRoom && state.prepare(id, connection, offerer);
    });
    connect(manager, &PeerManager::peerClosing, this, [&state](const QString &id) {
        if (auto output = state.remoteOutputs.value(id))
            output->setVideoFrame({});
        state.remoteOutputs.remove(id);
        state.peers.erase(id);
        state.call.setPeerSpeaking(id, false);
        emit state.owner.remotePeerVideoAvailableChanged(id, false);
        state.remote.setVideoFrame({});
    });
    connect(&controller, &CallController::peerCameraChanged, this, [&state](const QString &id, bool enabled) {
        const auto peer = state.peers.find(id);
        if (peer != state.peers.end()) {
            auto &receiver = *peer->second->receiver;
            std::lock_guard guard(receiver.mutex);
            if (receiver.enabled != enabled) {
                receiver.enabled = enabled;
                ++receiver.generation;
                receiver.latest = {};
            }
        }
        if (!enabled) {
            if (peer != state.peers.end())
                peer->second->displayedFrame = {};
            if (auto output = state.remoteOutputs.value(id))
                output->setVideoFrame({});
            emit state.owner.remotePeerVideoAvailableChanged(id, false);
            state.remote.setVideoFrame({});
        }
    });
    connect(&controller, &CallController::roomJoinedChanged, this,
            [&state](bool joined) { state.updateState(joined); });

    // запросы от CallController
    connect(&controller, &CallController::micToggleRequested, this, [&state](bool enabled) {
        if (state.inRoom)
            state.audio.onMicToggleRequested(enabled);
    });
    connect(&controller, &CallController::cameraToggleRequested, this, [&state](bool enabled) {
        if (state.inRoom)
            state.camera.onCameraToggleRequested(enabled);
    });

    // подтверждение для CallController
    connect(&audio, &AudioManager::micStateChanged, &controller, &CallController::micToggleConfirmed);
    connect(&controller, &CallController::micEnabledChanged, this, [&state](bool enabled) {
        state.capture.setAudioManager(enabled && state.inRoom ? &state.audio : nullptr);
    });
    connect(&audio, &AudioManager::inputThresholdChanged, this,
            [&state] { state.capture.setThreshold(state.audio.inputThreshold()); });
    connect(&state.capture, &AudioCaptureEncoder::speakingChanged, &controller, &CallController::setSpeaking);
    connect(&camera, &LocalCameraManager::cameraStateChanged, &controller, &CallController::cameraToggleConfirmed);

    connect(&audio, &AudioManager::mediaErrorOccurred, &controller, &CallController::mediaError);
    connect(&camera, &LocalCameraManager::mediaErrorOccurred, &controller, &CallController::mediaError);
    connect(&camera, &LocalCameraManager::videoFrameAvailable, this,
            [&state](const QVideoFrame &frame) { state.cameraFrame(frame); });
    connect(&controller, &CallController::cameraEnabledChanged, this, [&state](bool enabled) {
        ++state.captureGeneration;
        if (!enabled)
            state.local.setVideoFrame({});
        if (state.encoder)
            state.encoder->keyframe = true;
    });
    connect(&state.capture, &AudioCaptureEncoder::errorOccurred, this,
            [&state](const QString &message) { state.report(message); });
    connect(&state.capture, &AudioCaptureEncoder::packetReady, this,
            [&state](const QByteArray &packet, quint64 timestamp) {
                if (state.call.isMicEnabled())
                    for (auto &[id, peer] : state.peers)
                        peer->audioSender->send(packet, timestamp);
            });
    connect(&audio, &AudioManager::selectedOutputChanged, this, [&state] {
        for (auto &[id, peer] : state.peers)
            peer->audioSession.setOutputDevice(state.audio.outputDevice());
    });
    connect(&audio, &AudioManager::outputVolumeChanged, this, [&state] {
        for (auto &[id, peer] : state.peers)
            peer->audioSession.setVolume(state.audio.outputVolume());
    });
    connect(&state.drain, &QTimer::timeout, this, [&state] { state.deliverVideo(); });
}

CallMedia::~CallMedia() {
    impl->call.getPeerManager()->setPrepareMedia({});
    impl->call.getPeerManager()->closeAll();
    impl->updateState(false);
}

QVideoSink *CallMedia::localVideo() {
    return &impl->local;
}
QVideoSink *CallMedia::remoteVideo() {
    return &impl->remote;
}

bool CallMedia::localVideoAvailable() const {
    return impl->hasLocalVideo;
}

bool CallMedia::remoteVideoAvailable() const {
    return impl->hasRemoteVideo;
}

void CallMedia::attachVideoOutput(bool local, QVideoSink *output) {
    auto &connection = local ? impl->localOutput : impl->remoteOutput;
    auto *source = local ? localVideo() : remoteVideo();
    disconnect(connection);
    if (output) {
        connection = connect(source, &QVideoSink::videoFrameChanged, output, &QVideoSink::setVideoFrame);
        output->setVideoFrame(source->videoFrame());
    }
}

void CallMedia::attachRemoteVideoOutput(const QString &peerId, QVideoSink *output) {
    if (peerId.isEmpty() || !output)
        return;
    impl->remoteOutputs.insert(peerId, output);
    const auto peer = impl->peers.find(peerId);
    output->setVideoFrame(peer == impl->peers.end() ? QVideoFrame{} : peer->second->displayedFrame);
}

void CallMedia::detachRemoteVideoOutput(const QString &peerId, QVideoSink *output) {
    if (impl->remoteOutputs.value(peerId) == output)
        impl->remoteOutputs.remove(peerId);
}

bool CallMedia::remoteVideoAvailableForPeer(const QString &peerId) const {
    const auto peer = impl->peers.find(peerId);
    return peer != impl->peers.end() && peer->second->displayedFrame.isValid();
}
