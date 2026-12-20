qt_add_executable(core-tests
    PeerModelTest.cpp
)

target_link_libraries(core-tests PRIVATE
    Qt6::Test
    core
)

add_test(NAME core-tests COMMAND core-tests)

qt_add_executable(auth-client-tests AuthClientTest.cpp)
target_link_libraries(auth-client-tests PRIVATE Qt6::Test core)
add_test(NAME auth-client-tests COMMAND auth-client-tests)

qt_add_executable(rtp-packetizer-tests RtpPacketizerTest.cpp)
target_link_libraries(rtp-packetizer-tests PRIVATE Qt6::Test core)
add_test(NAME rtp-packetizer-tests COMMAND rtp-packetizer-tests)

qt_add_executable(h264-rtp-probe ../codec-spike/h264_rtp_probe.cpp)
target_link_libraries(h264-rtp-probe PRIVATE core)

qt_add_executable(call-tests CallTest.cpp)
target_link_libraries(call-tests PRIVATE Qt6::Test core)
add_test(NAME call-tests COMMAND call-tests)

qt_add_executable(media-track-tests MediaTrackTest.cpp)
target_link_libraries(media-track-tests PRIVATE Qt6::Test core)
add_test(NAME media-track-tests COMMAND media-track-tests)

qt_add_executable(opus-codec-tests OpusCodecTest.cpp)
target_link_libraries(opus-codec-tests PRIVATE Qt6::Test core)
add_test(NAME opus-codec-tests COMMAND opus-codec-tests)

qt_add_executable(h264-codec-tests H264CodecTest.cpp)
target_link_libraries(h264-codec-tests PRIVATE Qt6::Test core)
add_test(NAME h264-codec-tests COMMAND h264-codec-tests)

qt_add_executable(bidirectional-codec-tests BidirectionalCodecTest.cpp)
target_link_libraries(bidirectional-codec-tests PRIVATE Qt6::Test core)
add_test(NAME bidirectional-codec-tests COMMAND bidirectional-codec-tests)

qt_add_executable(video-frame-converter-tests VideoFrameConverterTest.cpp)
target_link_libraries(video-frame-converter-tests PRIVATE Qt6::Test core)
add_test(NAME video-frame-converter-tests COMMAND video-frame-converter-tests)

qt_add_executable(pcm-converter-tests PcmConverterTest.cpp)
target_link_libraries(pcm-converter-tests PRIVATE Qt6::Test core)
add_test(NAME pcm-converter-tests COMMAND pcm-converter-tests)

qt_add_executable(opus-frame-encoder-tests OpusFrameEncoderTest.cpp)
target_link_libraries(opus-frame-encoder-tests PRIVATE Qt6::Test core)
add_test(NAME opus-frame-encoder-tests COMMAND opus-frame-encoder-tests)

qt_add_executable(latest-video-frame-tests LatestVideoFrameTest.cpp)
target_link_libraries(latest-video-frame-tests PRIVATE Qt6::Test core)
add_test(NAME latest-video-frame-tests COMMAND latest-video-frame-tests)

qt_add_executable(camera-frame-routing-tests CameraFrameRoutingTest.cpp)
target_link_libraries(camera-frame-routing-tests PRIVATE Qt6::Test core)
add_test(NAME camera-frame-routing-tests COMMAND camera-frame-routing-tests)

qt_add_executable(audio-capture-encoder-tests AudioCaptureEncoderTest.cpp)
target_link_libraries(audio-capture-encoder-tests PRIVATE Qt6::Test core)
add_test(NAME audio-capture-encoder-tests COMMAND audio-capture-encoder-tests)

qt_add_executable(audio-frame-mailbox-tests AudioFrameMailboxTest.cpp)
target_link_libraries(audio-frame-mailbox-tests PRIVATE Qt6::Test core)
add_test(NAME audio-frame-mailbox-tests COMMAND audio-frame-mailbox-tests)

qt_add_executable(audio-playback-tests AudioPlaybackTest.cpp)
target_link_libraries(audio-playback-tests PRIVATE Qt6::Test core)
add_test(NAME audio-playback-tests COMMAND audio-playback-tests)

qt_add_executable(call-media-tests CallMediaTest.cpp)
target_link_libraries(call-media-tests PRIVATE Qt6::Test core LibJuice::LibJuice)
add_test(NAME call-media-tests COMMAND call-media-tests)
