qt_add_library(core STATIC
auth/AuthClient.h auth/AuthClient.cpp
call/CallController.h
media/CallMedia.h media/CallMedia.cpp
media/LocalCameraManager.h media/LocalCameraManager.cpp
media/AudioManager.h media/AudioManager.cpp
media/OpusCodec.h media/OpusCodec.cpp
media/OpusFrameEncoder.h media/OpusFrameEncoder.cpp
media/AudioCaptureEncoder.h media/AudioCaptureEncoder.cpp
media/OpusTrackSender.h media/OpusTrackSender.cpp
media/OpusReceiveDecoder.h media/OpusReceiveDecoder.cpp
media/IncomingOpusTrack.h media/IncomingOpusTrack.cpp
media/IncomingAudioSession.h media/IncomingAudioSession.cpp
media/AudioFrameMailbox.h media/AudioFrameMailbox.cpp
media/AudioPlayback.h media/AudioPlayback.cpp
media/H264Codec.h media/H264Codec.cpp
media/VideoFrameConverter.h media/VideoFrameConverter.cpp
media/LatestVideoFrame.h media/LatestVideoFrame.cpp
media/PcmConverter.h media/PcmConverter.cpp
models/PeerModel.h models/PeerModel.cpp
models/ChatModel.h models/ChatModel.cpp
chat/ChatController.h chat/ChatController.cpp
call/PeerManager.h call/PeerManager.cpp)

target_sources(core PRIVATE
    call/CallController.cpp
    call/CallController.h
    net/SignalClient.cpp
    net/SignalClient.h
    models/PeerModel.h
    models/PeerModel.cpp
    call/PeerManager.h
    call/PeerManager.cpp
)

target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Multimedia
    Qt6::WebSockets
    LibDataChannel::LibDataChannel
    Opus::opus
    meetplace_openh264
)
