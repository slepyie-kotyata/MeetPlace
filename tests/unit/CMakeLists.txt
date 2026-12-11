qt_add_executable(core-tests
    PeerModelTest.cpp
)

target_link_libraries(core-tests PRIVATE
    Qt6::Test
    core
)

add_test(NAME core-tests COMMAND core-tests)

qt_add_executable(rtp-packetizer-tests RtpPacketizerTest.cpp)
target_link_libraries(rtp-packetizer-tests PRIVATE Qt6::Test core)
add_test(NAME rtp-packetizer-tests COMMAND rtp-packetizer-tests)

qt_add_executable(call-tests CallTest.cpp)
target_link_libraries(call-tests PRIVATE Qt6::Test core)
add_test(NAME call-tests COMMAND call-tests)
